#ifndef SRC_HPP
#define SRC_HPP
#include <cstddef>

/**
 * 枚举类，用于枚举可能的置换策略
 */
enum class ReplacementPolicy { kDEFAULT = 0, kFIFO, kLRU, kMRU, kLRU_K };

/**
 * @brief 该类用于维护每一个页对应的信息以及其访问历史，用于在尝试置换时查询需要的信息。
 */
class PageNode {
public:
  PageNode() : page_id_(0), insertion_time_(0), last_access_time_(0),
               access_history_(nullptr), history_size_(0), history_capacity_(0) {}

  PageNode(std::size_t page_id, std::size_t time, std::size_t k)
    : page_id_(page_id), insertion_time_(time), last_access_time_(time),
      access_history_(nullptr), history_size_(0), history_capacity_(k) {
    if (k > 0) {
      access_history_ = new std::size_t[k];
      access_history_[0] = time;
      history_size_ = 1;
    }
  }

  ~PageNode() {
    delete[] access_history_;
  }

  void RecordAccess(std::size_t time, std::size_t /* k */) {
    last_access_time_ = time;

    // Update access history for LRU-K
    if (access_history_ != nullptr && history_capacity_ > 0) {
      // Shift history and add new access
      if (history_size_ < history_capacity_) {
        // Shift right to make room at the beginning
        for (std::size_t i = history_size_; i > 0; --i) {
          access_history_[i] = access_history_[i - 1];
        }
        access_history_[0] = time;
        history_size_++;
      } else {
        // History is full, shift and insert at the beginning
        for (std::size_t i = history_capacity_ - 1; i > 0; --i) {
          access_history_[i] = access_history_[i - 1];
        }
        access_history_[0] = time;
      }
    }
  }

  std::size_t GetPageId() const { return page_id_; }
  std::size_t GetInsertionTime() const { return insertion_time_; }
  std::size_t GetLastAccessTime() const { return last_access_time_; }
  std::size_t GetKthAccessTime(std::size_t k) const {
    if (history_size_ < k) {
      return static_cast<std::size_t>(-1); // Return max value to indicate -infinity
    }
    return access_history_[k - 1];
  }
  std::size_t GetHistorySize() const { return history_size_; }
  std::size_t GetEarliestAccessTime() const {
    if (history_size_ == 0) return insertion_time_;
    return access_history_[history_size_ - 1];
  }

private:
  std::size_t page_id_;
  std::size_t insertion_time_;
  std::size_t last_access_time_;
  std::size_t* access_history_;  // Circular buffer for access times
  std::size_t history_size_;
  std::size_t history_capacity_;
};

class ReplacementManager {
public:
  constexpr static std::size_t npos = -1;

  ReplacementManager() = delete;

  /**
   * @brief 初始化整个类
   * @param max_size 缓存池可以容纳的页数量的上限
   * @param k LRU-K所基于的常数k，在类销毁前不会变更
   * @param default_policy 在置换时，如果没有显式指示，则默认使用default_policy作为策略
   * @note 我们将保证default_policy的值不是ReplacementPolicy::kDEFAULT。
   */
  ReplacementManager(std::size_t max_size, std::size_t k, ReplacementPolicy default_policy)
    : max_size_(max_size), k_(k), default_policy_(default_policy),
      current_size_(0), current_time_(0) {
    pages_ = new PageNode*[max_size];
    for (std::size_t i = 0; i < max_size; ++i) {
      pages_[i] = nullptr;
    }
  }

  /**
   * @brief 析构函数
   * @note 我们将对代码进行Valgrind Memcheck，请保证你的代码不发生内存泄漏
   */
  ~ReplacementManager() {
    for (std::size_t i = 0; i < max_size_; ++i) {
      delete pages_[i];
    }
    delete[] pages_;
  }

  /**
   * @brief 重设当前默认的缓存置换政策
   * @param default_policy 新的默认政策，保证default_policy不是ReplacementPolicy::kDEFAULT
   */
  void SwitchDefaultPolicy(ReplacementPolicy default_policy) {
    default_policy_ = default_policy;
  }

  /**
   * @brief 访问某个页面。
   * @param page_id 访问页的编号
   * @param evict_id 需要被置换的页编号，如果不需要置换请将其设置为npos
   * @param policy 如果需要置换，那么置换所基于的策略
   * (a) 若访问的页已经在缓存池中，那么直接记录其访问信息。
   * (b) 若访问的页不在缓存池中，那么：
   *    1. 若缓存池已满，就从中依照policy置换一个页（彻底删除其对应节点），并将新访问的页加入缓存池，记录其访问
   *    2. 若缓存池未满，则直接将其加入缓存池并记录其访问
   * @note 我们不保证page_id在调用间连续，也不保证page_id的范围，只保证page_id在std::size_t内
   */
  void Visit(std::size_t page_id, std::size_t &evict_id, ReplacementPolicy policy = ReplacementPolicy::kDEFAULT) {
    if (policy == ReplacementPolicy::kDEFAULT) {
      policy = default_policy_;
    }

    current_time_++;
    evict_id = npos;

    // Check if page already exists
    for (std::size_t i = 0; i < max_size_; ++i) {
      if (pages_[i] != nullptr && pages_[i]->GetPageId() == page_id) {
        // Page already in cache, just update access time
        pages_[i]->RecordAccess(current_time_, k_);
        return;
      }
    }

    // Page not in cache
    if (current_size_ < max_size_) {
      // Cache not full, add page
      for (std::size_t i = 0; i < max_size_; ++i) {
        if (pages_[i] == nullptr) {
          pages_[i] = new PageNode(page_id, current_time_, k_);
          current_size_++;
          return;
        }
      }
    } else {
      // Cache full, need to evict
      evict_id = TryEvict(policy);

      // Remove the evicted page and add new one
      for (std::size_t i = 0; i < max_size_; ++i) {
        if (pages_[i] != nullptr && pages_[i]->GetPageId() == evict_id) {
          delete pages_[i];
          pages_[i] = new PageNode(page_id, current_time_, k_);
          return;
        }
      }
    }
  }

  /**
   * @brief 强制地删除特定的页（无论缓存池是否已满）
   * @param page_id 被删除页的编号
   * @return 如果成功删除，则返回true; 如果该页不存在于缓存池中，则返回false
   * 如果page_id存在于缓存池中，则删除它；否则，直接返回false
   */
  bool RemovePage(std::size_t page_id) {
    for (std::size_t i = 0; i < max_size_; ++i) {
      if (pages_[i] != nullptr && pages_[i]->GetPageId() == page_id) {
        delete pages_[i];
        pages_[i] = nullptr;
        current_size_--;
        return true;
      }
    }
    return false;
  }

  /**
   * @brief 查询特定策略下首先被置换的页
   * @param policy 置换策略
   * @return 当前策略下会被置换的页的编号。若缓存池没满，则返回npos
   * 不对缓存池做任何修改，只查询在需要置换的情况下，基于给定的政策，应该置换哪个页。
   * @note 如果缓存池没有满，请直接返回npos
   */
  [[nodiscard]] std::size_t TryEvict(ReplacementPolicy policy = ReplacementPolicy::kDEFAULT) const {
    if (current_size_ < max_size_) {
      return npos;
    }

    if (policy == ReplacementPolicy::kDEFAULT) {
      policy = default_policy_;
    }

    std::size_t evict_idx = max_size_;

    switch (policy) {
      case ReplacementPolicy::kFIFO: {
        // Evict the page with earliest insertion time
        std::size_t min_time = static_cast<std::size_t>(-1);
        for (std::size_t i = 0; i < max_size_; ++i) {
          if (pages_[i] != nullptr) {
            std::size_t insert_time = pages_[i]->GetInsertionTime();
            if (insert_time < min_time) {
              min_time = insert_time;
              evict_idx = i;
            }
          }
        }
        break;
      }
      case ReplacementPolicy::kLRU: {
        // Evict the page with earliest last access time
        std::size_t min_time = static_cast<std::size_t>(-1);
        for (std::size_t i = 0; i < max_size_; ++i) {
          if (pages_[i] != nullptr) {
            std::size_t last_time = pages_[i]->GetLastAccessTime();
            if (last_time < min_time) {
              min_time = last_time;
              evict_idx = i;
            }
          }
        }
        break;
      }
      case ReplacementPolicy::kMRU: {
        // Evict the page with latest last access time
        std::size_t max_time = 0;
        for (std::size_t i = 0; i < max_size_; ++i) {
          if (pages_[i] != nullptr) {
            std::size_t last_time = pages_[i]->GetLastAccessTime();
            if (last_time > max_time) {
              max_time = last_time;
              evict_idx = i;
            }
          }
        }
        break;
      }
      case ReplacementPolicy::kLRU_K: {
        // Evict the page with earliest k-th access time
        // If a page has fewer than k accesses, its k-th access is -infinity
        // We prioritize evicting pages with -infinity first
        // Among those with -infinity, evict the one with earliest first access
        bool found_incomplete = false;
        std::size_t min_first_time = static_cast<std::size_t>(-1);
        std::size_t min_kth_time = static_cast<std::size_t>(-1);

        for (std::size_t i = 0; i < max_size_; ++i) {
          if (pages_[i] != nullptr) {
            std::size_t kth_time = pages_[i]->GetKthAccessTime(k_);

            if (kth_time == static_cast<std::size_t>(-1)) {
              // Has fewer than k accesses - prioritize these
              std::size_t first_time = pages_[i]->GetEarliestAccessTime();
              if (!found_incomplete || first_time < min_first_time) {
                found_incomplete = true;
                min_first_time = first_time;
                evict_idx = i;
              }
            } else if (!found_incomplete) {
              // Has at least k accesses - only consider if no incomplete pages
              if (kth_time < min_kth_time) {
                min_kth_time = kth_time;
                evict_idx = i;
              }
            }
          }
        }
        break;
      }
      default:
        break;
    }

    if (evict_idx < max_size_) {
      return pages_[evict_idx]->GetPageId();
    }
    return npos;
  }

  /**
   * @brief 返回当前缓存管理器是否为空。
   */
  [[nodiscard]] bool Empty() const {
    return current_size_ == 0;
  }

  /**
   * @brief 返回当前缓存管理器是否已满（即是否页数量已经达到上限）
   */
  [[nodiscard]] bool Full() const {
    return current_size_ == max_size_;
  }

  /**
   * @brief 返回当前缓存管理器中页的数量
   */
  [[nodiscard]] std::size_t Size() const {
    return current_size_;
  }

private:
  std::size_t max_size_;
  std::size_t k_;
  ReplacementPolicy default_policy_;
  std::size_t current_size_;
  std::size_t current_time_;
  PageNode** pages_;
};
#endif
