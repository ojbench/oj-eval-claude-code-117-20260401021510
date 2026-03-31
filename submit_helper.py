#!/usr/bin/env python3
import sys
import os
sys.path.append('/workspace/problem_117/submit_acmoj')
from acmoj_client import ACMOJClient
import json

token = os.environ.get("ACMOJ_TOKEN")
client = ACMOJClient(token)

# Submit using git URL
git_url = "https://github.com/ojbench/oj-eval-claude-code-117-20260401021510.git"
result = client.submit_git(2509, git_url)

if result:
    print(json.dumps(result, indent=2))
else:
    exit(1)
