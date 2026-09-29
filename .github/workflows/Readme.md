# List of workflows and actions
This folder contains workflows that are helpful for maintaining a smooth and secure development process.

Workflows:
1. `qcom-preflight-checks.yml` This workflow performs Qualcomm preflight checks, including copyright validation, commit email verification, Repolinter checks, dependency review, and security scanning. See the Qualcomm Actions repository for more information.
2. `qhl-ci.yml` - This workflow validates the pull request by detecting modified files and executing the relevant QHL test cases by installing the community edition of Hexagon SDK.
3. `stale-issues.yaml` - This workflow will periodically run every 30 days to check for stalled issues and PRs. If the workflow detects any stalled issues and/or PRs, it will automatically leave just a comment to draw attention.
