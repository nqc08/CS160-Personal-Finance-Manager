"""Build and run checks in temporary folders, preserving real application data."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
common = [str(root / 'src' / name) for name in (
    'RecurringTransaction.cpp', 'Transaction.cpp', 'Wallet.cpp',
    'Income.cpp', 'Expense.cpp', 'display.cpp', 'Storage.cpp',
    'Statistics.cpp', 'StringUtils.cpp')]

with tempfile.TemporaryDirectory(prefix='pfm-recurring-') as temporary:
    folder = Path(temporary)
    flags = ['g++', '-std=c++17', '-Wall', '-Wextra', '-I' + str(root / 'include')]
    tests = folder / 'tests'
    app = folder / 'app'
    subprocess.run(flags + [str(root / 'tests/recurring_tests.cpp')] + common + ['-o', str(tests)], check=True)
    # LoadData creates the data directory, just as it does during application startup.
    (folder / 'data').mkdir()
    subprocess.run([str(tests)], cwd=folder, check=True)
    changes = folder / 'changes'
    (changes / 'data').mkdir(parents=True)
    subprocess.run([str(tests), '--changes'], cwd=changes, check=True)
    subprocess.run(flags + [str(root / 'src/main.cpp')] + common + ['-o', str(app)], check=True)

    cli = folder / 'cli'
    cli.mkdir()
    def run_cli(commands):
        result = subprocess.run([str(app)], cwd=cli, input='\n' + commands, text=True,
                                capture_output=True, timeout=10, check=True)
        return result.stdout

    # Create master records, then a recurring income eligible immediately.
    output = run_cli('1\n1\nW1\nCash\n1000\n\n'
                     '2\n1\nS1\nSalary\n\n'
                     '5\n1\nR1\n1\nCash\nSalary\n100\nMonthly pay\n1 1 2020\n0\n\n0\n')
    assert 'Recurring transaction added.' in output
    assert 'Created 1 recurring transaction(s).' in output
    assert 'Total Balance: 1100' in output

    # Reopening must preserve history and must not generate again this month.
    output = run_cli('4\n2\n\n0\n0\n')
    assert 'Data loaded successfully!' in output
    assert 'Created 1 recurring transaction(s).' not in output
    assert output.count('Monthly pay') == 1
    assert 'Total Balance: 1100' in output

    # Viewing the configuration shows the saved monthly marker and wallet/source names.
    output = run_cli('5\n2\n\n0\n')
    assert 'R1 | Income | 100 | Cash | Salary | Monthly pay' in output
    assert 'No end date' in output

    # A normal transaction also survives restart through the shared storage.
    output = run_cli('4\n1\n1\n21 11 2026\nSalary\nCash\n25\nNormal income\n\n0\n0\n')
    assert 'CREATE A NEW TRANSACTION: SUCCESS' in output
    output = run_cli('4\n2\n\n0\n0\n')
    assert output.count('Normal income') == 1
    assert output.count('Monthly pay') == 1
    assert 'Total Balance: 1125' in output
    # Edit a posted salary without rewriting this month's transaction.
    def recurring(answers):
        return run_cli('5\n' + answers + '\n\n0\n')

    def view_schedules():
        return recurring('2')

    def check_original_payment():
        history = run_cli('4\n2\n\n0\n')
        assert history.count('Monthly pay') == 1
        assert history.count('Normal income') == 1
        assert 'New salary' not in history
        assert 'Total Balance: 1125' in history

    assert 'Posted this month' in view_schedules()
    edit = ('3\nR1\n1\n  Cash  \n Salary \n250\nNew salary\n'
            '1 1 2020\n0\n')
    output = recurring(edit + '0')
    assert 'No changes made.' in output
    assert 'Monthly pay' in view_schedules()
    check_original_payment()

    output = recurring(edit + '1')
    assert 'Schedule updated.' in output
    assert 'Created 1 recurring' not in output
    output = view_schedules()
    assert 'R1 | Income | 250 | Cash | Salary | New salary' in output
    assert 'Posted this month' in output
    check_original_payment()

    # Both cancellation and confirmation survive leaving the menu.
    output = recurring('4\nR1\n0')
    assert 'No changes made.' in output
    assert 'New salary' in view_schedules()
    output = recurring('4\nR1\n1')
    assert 'Schedule removed.' in output
    assert 'No recurring transactions.' in view_schedules()
    check_original_payment()

    # Add an expense after removing the final entry. It ends in the past.
    output = run_cli('3\n1\nC1\nFood\n\n0\n')
    output = recurring('1\nR2\n2\nCash\nFood\n35\nOld lunch\n'
                       '1 1 2000\n1\n31 12 2000')
    assert 'Recurring transaction added.' in output
    assert 'Created 1 recurring' not in output
    output = view_schedules()
    assert 'R2 | Expense | 35 | Cash | Food | Old lunch' in output
    assert 'End: 31/12/2000' in output
    assert 'Last generated: Never' in output
    assert 'Status: Ended' in output
    check_original_payment()

    # Reject malformed answers without accepting a valid numeric prefix.
    def rejected(answers, reason):
        result = recurring(answers)
        assert reason in result, (answers, result[-800:])
        assert 'Recurring transaction added.' not in result
        assert 'Schedule updated.' not in result
        assert 'Schedule removed.' not in result
        assert 'Created 1 recurring' not in result
        assert 'Total Balance: 1125' in result

    rejected('9', 'Invalid option.')
    rejected('1extra', 'Enter one whole number.')
    rejected('1\n', 'Enter an ID without spaces.')
    rejected('1\nTwo words', 'Enter an ID without spaces.')
    rejected('1\nR2', 'Recurring ID already exists.')
    rejected('3\nunknown', 'Recurring ID not found.')
    rejected('4\nunknown', 'Recurring ID not found.')
    rejected('4\nR2\n2', 'No changes made.')
    rejected('1\nR3\n3', 'Invalid type.')
    rejected('1\nR3\n1\nBank', 'Wallet not found.')
    rejected('1\nR3\n1\nCash\nBonus', 'Income source not found.')
    rejected('1\nR3\n2\nCash\nTravel', 'Expense category not found.')

    amount_prompt = '1\nR3\n1\nCash\nSalary\n'
    for amount in ['0', '-1']:
        rejected(amount_prompt + amount, 'Amount must be positive.')
    for amount in ['2.50', '10abc', '1 2', '9223372036854775808']:
        rejected(amount_prompt + amount, 'Enter one whole number.')

    start_prompt = amount_prompt + '20\nTest\n'
    for date in ['31 4 2024', '29 2 2025', '1 1', '1 1 2024 extra']:
        rejected(start_prompt + date, 'Enter a valid calendar date.')
    end_prompt = start_prompt + '29 2 2024\n'
    rejected(end_prompt + '2', 'Choose 1 or 0.')
    rejected(end_prompt + '1\n28 2 2024', 'End date cannot be before')
    rejected(end_prompt + '1\n31 6 2024', 'Enter a valid calendar date.')
    rejected('3\nR2\n2\nCash\nFood\n-1', 'Amount must be positive.')

    # EOF during an edit must discard the unfinished replacement.
    run_cli('5\n3\nR2\n2\nCash\nFood\n50\n')
    output = view_schedules()
    assert 'R2 | Expense | 35 | Cash | Food | Old lunch' in output
    assert 'R3 |' not in output
    check_original_payment()

    # A blocked income remains saved but has no monthly marker.
    output = recurring(amount_prompt + '9223372036854775807\nLarge\n1 1 2000\n0')
    assert 'Skipped R3: Amount exceeds balance limits.' in output
    output = run_cli('\n5\n2\n\n0\n')
    assert 'Skipped R3: Amount exceeds balance limits.' in output
    assert 'Last generated: Never | Status: Amount exceeds balance limits' in output
    assert 'Total Balance: 1125' in output
    assert 'Created 1 recurring' not in output

    # Repair the amount and verify the pending entry posts exactly once.
    output = run_cli('\n5\n3\nR3\n1\nCash\nSalary\n5\nFixed\n1 1 2000\n0\n1\n\n0\n')
    assert 'Schedule updated.' in output
    assert 'Created 1 recurring transaction(s).' in output
    output = run_cli('4\n2\n\n0\n')
    assert output.count('Fixed') == 1
    assert 'Total Balance: 1130' in output

    startup = folder / 'startup'
    (startup / 'data').mkdir(parents=True)
    subprocess.run([str(tests), '--seed-startup'], cwd=startup, check=True)
    output = subprocess.run([str(app)], cwd=startup, input='\n\n4\n2\n\n0\n0\n',
                            text=True, capture_output=True, timeout=10, check=True).stdout
    assert 'Created 1 recurring transaction(s).' in output
    assert output.count('Monthly test') == 1
    assert 'Total Balance: 1100' in output
    output = subprocess.run([str(app)], cwd=startup, input='\n0\n', text=True,
                            capture_output=True, timeout=10, check=True).stdout
    assert 'Created 1 recurring transaction(s).' not in output
    assert 'Total Balance: 1100' in output
    print('CLI creation, startup generation, restart, history, and duplicate-prevention checks passed.')
