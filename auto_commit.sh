#!/bin/bash
# Auto-commit script for Rokid hardware exploration

while true; do
    echo "[$(date '+%Y-%m-%d %H:%M:%S')] Auto-commit cycle starting..."
    
    # Add all changes
    git add -A
    
    # Check if there are changes to commit
    if ! git diff --cached --quiet; then
        # Commit with timestamp
        git commit -m "Auto-update: Rokid hardware exploration - $(date '+%Y-%m-%d %H:%M:%S')"
        echo "[$(date '+%Y-%m-%d %H:%M:%S')] Changes committed"
    else
        echo "[$(date '+%Y-%m-%d %H:%M:%S')] No changes to commit"
    fi
    
    # Wait 5 minutes
    sleep 300
done