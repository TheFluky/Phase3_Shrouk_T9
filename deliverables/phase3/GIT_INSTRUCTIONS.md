# Git Instructions

Run these commands from the project root in PowerShell:

```powershell
git init
git add .
git status
git commit -m "Build campus parking management system"
```

The `.gitignore` excludes generated CMake output, SQLite database files, and Visual Studio state. Before committing, review `git status` and ensure no campus or personal data has been added to the database. To create a local branch, use `git switch -c <branch-name>`. No remote repository is configured by this project.
