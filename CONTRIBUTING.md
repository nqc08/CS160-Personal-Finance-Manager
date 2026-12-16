# Contributing Guidelines

Thank you for contributing to this project! To keep our codebase clean, consistent, and easy to collaborate on, please follow the guidelines below.

## 1. Development Setup

1. Clone the repository to your local machine:
   ```bash
   git clone <repository-url>
   cd <project-folder>
   ```
2. Install the required dependencies and make sure the project builds and runs locally before making any changes.

## 2. Git Workflow

1. Follow our branch naming convention:
   - New feature: `feat/<feature-name>` (e.g., `feat/dynamic-array`)
   - Bug fix: `fix/<bug-description>` (e.g., `fix/memory-leak-on-pop`)
   - Documentation: `docs/<topic>` (e.g., `docs/update-readme`)
   - Refactoring: `refactor/<scope>` (e.g., `refactor/cleanup-helpers`)
2. Write clear, descriptive commit messages using the imperative mood:
   - `feat: add resize logic to dynamic array`
   - `fix: prevent out-of-bounds access in pop_back`
   - `docs: add AI usage declaration guidelines`
3. Keep your branch up to date with `main` before opening a Pull Request (PR) to avoid merge conflicts.
4. Open a **Pull Request** and request a review from at least one teammate before merging.

## 3. Code Style & Quality

- Use clear, meaningful names for variables, functions, and classes.
- Keep functions focused on a single responsibility and add brief comments for non-trivial logic.
- Remove any temporary debug logs (`console.log`, `print`, `cout`, etc.) and commented-out code before committing.
- Verify that your code compiles without warnings/errors and passes all test cases before submitting a PR.

## 4. Reporting Bugs & Suggesting Features

- Open an **Issue** on the repository using the appropriate label (`bug` or `enhancement`).
- When reporting a bug, please include:
  - Steps to reproduce the issue.
  - Expected behavior vs. actual behavior.
  - Relevant error logs, input data, or screenshots.

## 5. AI Usage Policy

- Team members are permitted to use AI tools for brainstorming program structure, generating boilerplate/sample code, and debugging.
- **Accountability:** You are fully responsible for understanding, reviewing, adapting, and testing any AI-generated code before committing it to the repository.
- **Documentation:** Save your complete AI interaction logs (prompts and responses) throughout development so you can include them in your individual **AI Usage Declaration** upon project submission.