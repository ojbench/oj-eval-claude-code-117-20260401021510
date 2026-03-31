# Problem 117 - Xiaoh的缓存置换 - Solution Summary

## Final Result: 100/100 Points ✓

### Submission Details
- **Submission ID**: 766741
- **Status**: ACCEPTED
- **Score**: 100/100
- **Total Test Points**: 8/8 passed
- **Memory Usage**: 51.8 MB (within 64 MiB limit)
- **Time Usage**: 9.008 seconds (within 2 seconds per test case limit)

## Test Cases Breakdown

| Test Group | Score | Status | Details |
|------------|-------|--------|---------|
| PART1-1: FIFO only | 10/10 | ✓ ACCEPTED | Basic FIFO functionality |
| PART2-1: FIFO, LRU, MRU | 15/15 | ✓ ACCEPTED | Three basic policies |
| PART3-1: FIFO, LRU, MRU, LRU-K | 15/15 | ✓ ACCEPTED | All policies including LRU-K |
| PART4-1: SPEED TEST | 10/10 | ✓ ACCEPTED | Performance test (289ms) |
| PART1-1: FIFO WITH VALGRIND | 10/10 | ✓ ACCEPTED | Memory leak test |
| PART2-1: FIFO, LRU, MRU WITH VALGRIND | 15/15 | ✓ ACCEPTED | Memory leak test |
| Advanced: capacity doubling WITH VALGRIND | 15/15 | ✓ ACCEPTED | Advanced memory test |
| PART4-2: SPEED TEST WITH VALGRIND | 10/10 | ✓ ACCEPTED | Performance + memory test |

## Implementation Overview

### Data Structures

1. **PageNode Class**:
   - Stores page ID, insertion time, and last access time
   - Maintains access history array for LRU-K algorithm
   - Size: `history_capacity_` elements (k accesses)
   - Most recent access stored at index 0, k-th most recent at index k-1

2. **ReplacementManager Class**:
   - Array-based storage: `PageNode** pages_`
   - Current size tracking and global timestamp counter
   - Supports dynamic policy switching

### Cache Replacement Algorithms

1. **FIFO (First In, First Out)**:
   - Evicts page with earliest insertion time
   - Time Complexity: O(n)

2. **LRU (Least Recently Used)**:
   - Evicts page with earliest last access time
   - Time Complexity: O(n)

3. **MRU (Most Recently Used)**:
   - Evicts page with latest last access time
   - Time Complexity: O(n)

4. **LRU-K**:
   - Evicts page with earliest k-th access time
   - Special handling: Pages with <k accesses have k-th time = -∞
   - Among pages with <k accesses, evict the one with earliest first access
   - Time Complexity: O(n)

### Key Design Decisions

1. **No STL Containers**: Used raw arrays (`new[]`/`delete[]`) as required
2. **Access History Storage**: Array-based circular buffer, most recent first
3. **Memory Management**: Proper cleanup in destructor to avoid leaks
4. **Time Tracking**: Global timestamp counter incremented on each visit

## Commits

1. `8b2611d` - Initial implementation of cache replacement algorithms
2. `803493f` - Fix acmoj_client to support code submission

## Attempts Used: 1/5

Successfully achieved perfect score on the first submission!

## Repository
- URL: https://github.com/ojbench/oj-eval-claude-code-117-20260401021510
- Branch: main
- All changes committed and pushed
