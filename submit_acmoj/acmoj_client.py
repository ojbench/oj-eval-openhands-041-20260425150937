#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
ACMOJ API Client Command Line Tool - C++ File Submission Version v2.2

Usage Examples:
1. Submit C++ source file:
   python3 acmoj_client.py --token ${ACMOJ_TOKEN} submit --problem-id ${ACMOJ_PROBLEM_ID} --language cpp --code-file .cpp/.hpp/.h
   The returned result contains submission_id information, please save it for subsequent status queries

2. Query submission status:
   python3 acmoj_client.py --token ${ACMOJ_TOKEN} status --submission-id <your_submission_id>
   Note: Evaluation takes time, it's recommended to wait 10 seconds before querying status
   For example, if the returned result shows "status": "compiling" or "status": "pending", 
   it means the evaluation is still in progress or queued, please check again later

3. Abort submission:
   python3 acmoj_client.py --token ${ACMOJ_TOKEN} abort --submission-id <your_submission_id>
   Abort the evaluation of the specified submission
"""

import requests
import json
import time
import argparse
import os
from typing import Dict, Any, Optional
from datetime import datetime


class ACMOJClient:
    def __init__(self, access_token: str):
        self.api_base = "https://acm.sjtu.edu.cn/OnlineJudge/api/v1"
        self.access_token = access_token
        self.submission_log_file = '/workspace/submission_ids.log'
        
    def _get_headers(self, content_type="application/x-www-form-urlencoded"):
        return {
            "Authorization": f"Bearer {self.access_token}",
            "Content-Type": content_type,
            "User-Agent": "ACMOJ-Python-Client/2.2"
        }

    def _make_request(self, method: str, endpoint: str, data: Dict[str, Any] = None, 
                     params: Dict[str, Any] = None, use_json: bool = False) -> Optional[Dict]:
        url = f"{self.api_base}{endpoint}"
        response = None
        try:
            headers = self._get_headers("application/json" if use_json else "application/x-www-form-urlencoded")
            if method.upper() == "GET":
                response = requests.get(url, headers=headers, params=params, timeout=10, proxies={"https": None, "http": None})
            elif method.upper() == "POST":
                if use_json:
                    response = requests.post(url, headers=headers, json=data, timeout=10, proxies={"https": None, "http": None})
                else:
                    response = requests.post(url, headers=headers, data=data, timeout=10, proxies={"https": None, "http": None})
            else:
                print(f"Unsupported HTTP method: {method}")
                return None

            if response.status_code == 204:
                return {"status": "success", "message": "Operation successful"}

            response.raise_for_status()
            
            if response.content:
                return response.json()
            else:
                return {"status": "success"}

        except requests.exceptions.RequestException as e:
            print(f"API Request failed: {e}")
            if response is not None:
                print(f"Response status code: {response.status_code}")
                print(f"Response text: {response.text}")
            return None

    def _save_submission_id(self, submission_id):
        try:
            timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
            log_entry = {
                "timestamp": timestamp,
                "submission_id": submission_id
            }
            
            with open(self.submission_log_file, 'a') as f:
                f.write(json.dumps(log_entry) + '\n')
            
            print(f"✅ Submission ID {submission_id} saved to {self.submission_log_file}")
        except Exception as e:
            print(f"⚠️ Warning: Failed to save submission ID: {e}")

    def submit_git(self, problem_id: int, git_url: str) -> Optional[Dict]:
        data = {"language": "git", "code": git_url}
        print(f"Submitting with data: {data}")
        # Try form-encoded
        result = self._make_request("POST", f"/problem/{problem_id}/submit", data=data, use_json=False)
        if result and 'id' in result:
            self._save_submission_id(result['id'])

        return result
    
    def submit_code(self, problem_id: int, language: str, code: str) -> Optional[Dict]:
        data = {"language": language, "code": code}
        result = self._make_request("POST", f"/problem/{problem_id}/submit", data=data, use_json=False)
        if result and 'id' in result:
            self._save_submission_id(result['id'])
        return result

    def get_submission_detail(self, submission_id: int) -> Optional[Dict]:
        return self._make_request("GET", f"/submission/{submission_id}")

    def abort_submission(self, submission_id: int) -> Optional[Dict]:
        return self._make_request("POST", f"/submission/{submission_id}/abort")


def main():
    parser = argparse.ArgumentParser(description="ACMOJ API Command Line Client")
    parser.add_argument("--token", help="ACMOJ Access Token", 
                       default=os.environ.get("ACMOJ_TOKEN"))
    
    subparsers = parser.add_subparsers(dest="command", required=True)

    # Submit via Git URL or code file
    submit_parser = subparsers.add_parser("submit", help="Submit via Git repository URL or code file")
    submit_parser.add_argument("--problem-id", type=int, required=True, help="Problem ID")
    submit_parser.add_argument("--git-url", type=str, help="Git repository URL (optional, will use current repo if not provided)")
    submit_parser.add_argument("--code-file", type=str, help="Path to the source code file (for direct code submission)")
    submit_parser.add_argument("--language", type=str, default="cpp", help="Programming language (default: cpp)")

    # Sub-command for checking submission status
    status_parser = subparsers.add_parser("status", help="Check submission status")
    status_parser.add_argument("--submission-id", type=int, required=True, help="Submission ID")

    # Sub-command for aborting submission
    abort_parser = subparsers.add_parser("abort", help="Abort submission evaluation")
    abort_parser.add_argument("--submission-id", type=int, required=True, help="Submission ID")

    args = parser.parse_args()

    if not args.token:
        print("Error: Access token not provided. Use --token or set ACMOJ_TOKEN environment variable.")
        return

    client = ACMOJClient(args.token)

    if args.command == "submit":
        # Check if we should submit code file or git URL
        if hasattr(args, 'code_file') and args.code_file:
            # Submit code file
            try:
                with open(args.code_file, 'r', encoding='utf-8') as f:
                    code_text = f.read()
            except FileNotFoundError:
                print(f"Error: Code file not found at {args.code_file}")
                exit(1)
            except Exception as e:
                print(f"Error: Failed to read code file: {e}")
                exit(1)
            
            result = client.submit_code(args.problem_id, args.language, code_text)
        else:
            # Get git URL
            if hasattr(args, 'git_url') and args.git_url:
                git_url = args.git_url
            else:
                # Try to get git URL from current repository
                import subprocess
                try:
                    result = subprocess.run(['git', 'remote', 'get-url', 'origin'], 
                                          capture_output=True, text=True, check=True)
                    git_url = result.stdout.strip()
                    # Remove credentials from URL if present
                    if '@' in git_url:
                        parts = git_url.split('@')
                        if len(parts) == 2:
                            protocol_user = parts[0].split('://')
                            if len(protocol_user) == 2:
                                git_url = f"{protocol_user[0]}://{parts[1]}"
                    print(f"Using git URL from current repository: {git_url}")
                except subprocess.CalledProcessError:
                    print("Error: Could not get git URL from current repository. Please provide --git-url")
                    exit(1)
            
            result = client.submit_git(args.problem_id, git_url)

    elif args.command == "status":
        result = client.get_submission_detail(args.submission_id)
    elif args.command == "abort":
        result = client.abort_submission(args.submission_id)

    if result:
        print(json.dumps(result))
    else:
        # Exit with a non-zero status code to indicate failure to shell scripts
        exit(1)


if __name__ == "__main__":
    main()