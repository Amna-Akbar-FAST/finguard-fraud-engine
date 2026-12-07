#include "FinGuard.h"
#include "TransactionQueue.h"
#include "AccountHashTable.h"
#include "AuditStack.h"
#include "TransactionBST.h"
#include "AlertMaxHeap.h"
#include "FraudRuleEngine.h"

#include <iostream>
#include <iomanip>
#include <limits>
#include <string>
#include <cstdlib>

using namespace std;

// GLOBAL CONSOLE COLORS
const char* RED = "\033[31m";
const char* GREEN = "\033[32m";
const char* YELLOW = "\033[33m";
const char* BLUE = "\033[34m";
const char* MAGENTA = "\033[35m";
const char* CYAN = "\033[36m";
const char* WHITE = "\033[37m";
const char* RESET = "\033[0m";

// HELPER: SEED ACCOUNT BASELINE PROFILES

void initializeAccountProfiles(const Transaction* transactions, int count, AccountHashTable& accountTable)
{
    for (int i = 0; i < count; i++)
    {
        const Transaction& txn = transactions[i];

        if (!accountTable.contains(txn.accountID))
        {
            accountTable.insertOrUpdate(txn.accountID, txn.amount, txn.location, 1, -1);
        }
    }
}

// [1] INGEST CSV INTO QUEUE

bool ingestCSVIntoQueue(TransactionQueue& transactionQueue, AccountHashTable& accountTable, bool& isIngested)
{
    if (isIngested)
    {
        cout << YELLOW << "\n[INFO] CSV dataset has already been ingested into the pipeline.\n"
            << "Pending Queue Records: " << transactionQueue.size() << '\n' << RESET;
        return true;
    }

    const int MAX_RECORDS = 100;
    Transaction* transactions = new Transaction[MAX_RECORDS];

    string filePath = "data/transactions.csv";
    int loadedCount = loadTransactionsFromCSV(filePath, transactions, MAX_RECORDS);

    if (loadedCount <= 0)
    {
        filePath = "../data/transactions.csv";
        loadedCount = loadTransactionsFromCSV(filePath, transactions, MAX_RECORDS);
    }

    if (loadedCount <= 0)
    {
        cout << RED << "\n[ERROR] Could not load 'data/transactions.csv'. Verify file path.\n" << RESET;
        delete[] transactions;
        return false;
    }

    displayTransactions(transactions, loadedCount);

    for (int i = 0; i < loadedCount; i++)
    {
        transactionQueue.enqueue(transactions[i]);
    }

    initializeAccountProfiles(transactions, loadedCount, accountTable);

    delete[] transactions;
    transactions = nullptr;
    isIngested = true;

    cout << GREEN << "\n[SUCCESS] Ingested " << transactionQueue.size()
        << " transactions into FIFO Queue and seeded "
        << accountTable.size() << " account profiles in Hash Table.\n" << RESET;

    return true;
}

// SINGLE TRANSACTION SCORING, ROUTING & TRIAGE

bool processSingleTransaction(TransactionQueue& transactionQueue,
    AccountHashTable& accountTable,
    AuditStack& auditStack,
    TransactionBST& transactionBST,
    AlertMaxHeap& alertHeap,
    bool verbose = true)
{
    Transaction txn;

    if (!transactionQueue.dequeue(txn))
    {
        if (verbose)
        {
            cout << YELLOW << "\n[INFO] No pending transactions in the Queue.\n" << RESET;
        }
        return false;
    }

    AccountProfile profileBefore;
    bool hasProfile = accountTable.getProfile(txn.accountID, profileBefore);

    if (verbose && hasProfile)
    {
        cout << WHITE << "\n------------------------------------------------------------\n"
            << "Processing " << txn.transactionID
            << " | Account: " << txn.accountID
            << " | Amount: $" << fixed << setprecision(2) << txn.amount
            << " | Time: " << txn.timestamp
            << " | Loc: " << txn.location
            << " | Merchant: " << txn.merchantType << "\n"
            << "Baseline -> Avg Spend: $" << profileBefore.avgSpend
            << " | Home City: " << profileBefore.homeCity
            << " | Txn Count: " << profileBefore.txnCount << '\n' << RESET;
    }

    FraudRuleEngine::evaluateTransaction(txn, accountTable);

    if (txn.riskScore >= 50)
    {
        alertHeap.insert(txn);
        auditStack.push(txn, "FLAGGED");

        if (verbose)
        {
            cout << RED << "[ALERT - FLAGGED] Risk Score: " << txn.riskScore
                << " | Reason(s): " << txn.flagReason
                << " -> Inserted into Alert Max-Heap.\n" << RESET;
        }
    }
    else
    {
        if (txn.flagReason == "NONE" || txn.flagReason.empty())
        {
            txn.flagReason = "CLEARED";
        }

        if (hasProfile && profileBefore.lastActiveTimestamp != -1)
        {
            accountTable.updateAverageSpend(txn.accountID, txn.amount);
        }

        auditStack.push(txn, "CLEARED");

        if (verbose)
        {
            cout << GREEN << "[CLEARED] Risk Score: " << txn.riskScore
                << " | Notes: " << txn.flagReason
                << " -> Running average updated.\n" << RESET;
        }
    }

    if (hasProfile && txn.timestamp > profileBefore.lastActiveTimestamp)
    {
        accountTable.updateLastActiveTimestamp(txn.accountID, txn.timestamp);
    }

    transactionBST.insert(txn);

    if (verbose)
    {
        cout << CYAN << "Archived in BST (Total BST records: "
            << transactionBST.size() << ").\n" << RESET;
    }

    return true;
}

// [2] PROCESS NEXT / ALL TRANSACTIONS

void handleProcessTransactions(TransactionQueue& transactionQueue,
    AccountHashTable& accountTable,
    AuditStack& auditStack,
    TransactionBST& transactionBST,
    AlertMaxHeap& alertHeap)
{
    if (transactionQueue.isEmpty())
    {
        cout << YELLOW << "\n[INFO] Transaction Queue is empty. Use [1] to ingest CSV data first.\n" << RESET;
        return;
    }

    int mode = 0;

    cout << CYAN << "\n--- Process Transactions ---\n"
        << "  1. Process Next Single Transaction\n"
        << "  2. Process ALL Pending Transactions (" << transactionQueue.size() << " remaining)\n"
        << RESET;

    cout << BLUE << "Select mode (1-2): " << RESET;

    if (!(cin >> mode) || (mode != 1 && mode != 2))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << RED << "Invalid selection. Returning to main menu.\n" << RESET;
        return;
    }

    if (mode == 1)
    {
        processSingleTransaction(transactionQueue, accountTable, auditStack, transactionBST, alertHeap, true);
    }
    else
    {
        int processedCount = 0;
        int alertsBefore = alertHeap.size();

        while (!transactionQueue.isEmpty())
        {
            if (processSingleTransaction(transactionQueue, accountTable, auditStack, transactionBST, alertHeap, false))
            {
                processedCount++;
            }
        }

        int newAlerts = alertHeap.size() - alertsBefore;

        cout << GREEN << "\n========== BATCH FRAUD TRIAGE COMPLETE ==========\n"
            << "Transactions Processed : " << processedCount << '\n'
            << "Flagged Fraud Alerts   : " << newAlerts << " (Score >= 50 -> Max-Heap)\n"
            << "Cleared Transactions   : " << (processedCount - newAlerts) << " (Score < 50 -> Avg Updated)\n"
            << "Total BST Records      : " << transactionBST.size() << '\n'
            << "=================================================\n" << RESET;
    }
}

// [3] RESOLVE HIGHEST-RISK ALERT

void resolveHighestRiskAlert(AlertMaxHeap& alertHeap, AuditStack& auditStack)
{
    Transaction txn;

    if (!alertHeap.extractMax(txn))
    {
        cout << YELLOW << "\n[INFO] No active fraud alerts in the Max-Heap.\n" << RESET;
        return;
    }

    cout << GREEN << "\n[RESOLVED ALERT] Transaction: " << txn.transactionID
        << " | Account: " << txn.accountID
        << " | Amount: $" << fixed << setprecision(2) << txn.amount
        << " | Risk Score: " << txn.riskScore
        << " | Triggered Rules: " << txn.flagReason << '\n' << RESET;

    txn.flagReason = "RESOLVED";
    auditStack.push(txn, "RESOLVED");
}

// [4] SEARCH AMOUNT RANGE (BST)

void searchAmountRangeBST(const TransactionBST& transactionBST)
{
    if (transactionBST.isEmpty())
    {
        cout << YELLOW << "\n[INFO] BST is empty. Process transactions first using [2].\n" << RESET;
        return;
    }

    double minAmount = 0.0, maxAmount = 0.0;

    cout << BLUE << "\nEnter minimum amount ($): " << RESET;

    if (!(cin >> minAmount))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << RED << "Invalid minimum amount.\n" << RESET;
        return;
    }

    cout << BLUE << "Enter maximum amount ($): " << RESET;

    if (!(cin >> maxAmount))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << RED << "Invalid maximum amount.\n" << RESET;
        return;
    }

    transactionBST.rangeQuery(minAmount, maxAmount);
}

// [5] LOOKUP USER PROFILE (HASH TABLE)

void lookupUserProfile(const AccountHashTable& accountTable)
{
    if (accountTable.isEmpty())
    {
        cout << YELLOW << "\n[INFO] Hash Table is empty. Ingest CSV data first using [1].\n" << RESET;
        return;
    }

    string accountID;

    cout << BLUE << "\nEnter Account ID (e.g., ACC101): " << RESET;
    cin >> accountID;

    AccountProfile profile;

    if (!accountTable.getProfile(accountID, profile))
    {
        cout << RED << "[NOT FOUND] No profile exists for Account ID '" << accountID << "'.\n" << RESET;
        return;
    }

    cout << CYAN << "\n========== ACCOUNT PROFILE (HASH TABLE) ==========\n" << RESET;

    cout << WHITE << "Account ID            : " << profile.accountID << '\n'
        << "Average Spend         : $" << fixed << setprecision(2) << profile.avgSpend << '\n'
        << "Home City             : " << profile.homeCity << '\n'
        << "Cleared Txn Count     : " << profile.txnCount << '\n'
        << "Last Active Timestamp : " << profile.lastActiveTimestamp << '\n' << RESET;

    cout << CYAN << "==================================================\n" << RESET;
}

// [6] UNDO LAST RESOLUTION (STACK)

void undoLastResolution(AlertMaxHeap& alertHeap, AuditStack& auditStack)
{
    AuditAction latestAction;

    if (!auditStack.top(latestAction) || latestAction.action != "RESOLVED")
    {
        cout << YELLOW << "\n[INFO] The latest audit action is not a resolution. Nothing to undo.\n" << RESET;
        return;
    }

    auditStack.pop(latestAction);
    latestAction.transaction.flagReason = "RESTORED_FROM_UNDO";

    alertHeap.insert(latestAction.transaction);
    auditStack.push(latestAction.transaction, "UNDO_RESOLUTION");

    cout << GREEN << "\n[UNDO SUCCESS] Restored alert " << latestAction.transaction.transactionID
        << " (Risk Score: " << latestAction.transaction.riskScore
        << ") back to the Alert Max-Heap.\n" << RESET;
}

// [7] SYSTEM DATA STRUCTURE INSPECTOR

void inspectDataStructures(const TransactionQueue& transactionQueue,
    const AlertMaxHeap& alertHeap,
    const AuditStack& auditStack,
    const TransactionBST& transactionBST,
    const AccountHashTable& accountTable)
{
    int subChoice = 0;

    cout << CYAN << "\n--- Inspect Data Structures ---\n"
        << "  1. View Pending Transaction Queue (FIFO)\n"
        << "  2. View Active Fraud Alerts (Max-Heap)\n"
        << "  3. View Analyst Audit History (Stack)\n"
        << "  4. View All Processed Transactions Sorted by Amount (BST In-Order)\n"
        << "  5. View All Account Profiles (Hash Table)\n" << RESET;

    cout << BLUE << "Select view (1-5): " << RESET;

    if (!(cin >> subChoice))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << RED << "Invalid selection.\n" << RESET;
        return;
    }

    switch (subChoice)
    {
    case 1:
        transactionQueue.displayQueue();
        break;
    case 2:
        alertHeap.displayHeap();
        break;
    case 3:
        auditStack.displayHistory();
        break;
    case 4:
        transactionBST.inOrder();
        break;
    case 5:
        accountTable.displayTable();
        break;
    default:
        cout << RED << "Invalid option.\n" << RESET;
    }
}

// MAIN CONSOLE APPLICATION LOOP

int main()
{
    TransactionQueue transactionQueue;
    AccountHashTable accountTable;
    AuditStack auditStack;
    TransactionBST transactionBST;
    AlertMaxHeap alertHeap;

    bool isIngested = false;
    int choice = -1;

    cout << CYAN << "====================================================================\n"
        << "        FINGUARD: REAL-TIME FINANCIAL FRAUD DETECTION ENGINE        \n"
        << "====================================================================\n" << RESET;

    while (choice != 0)
    {
        cout << CYAN << "\n==================== FINGUARD MAIN MENU ====================\n" << RESET;

        cout << WHITE << "  [1] Ingest CSV into Queue" << (isIngested ? " [LOADED]" : " [PENDING]") << '\n'
            << "  [2] Process Next / All Transactions (Queue: " << transactionQueue.size() << ")\n"
            << "  [3] Resolve Highest-Risk Alert (Pop Max-Heap | Alerts: " << alertHeap.size() << ")\n"
            << "  [4] Search Amount Range (BST | Archived: " << transactionBST.size() << ")\n"
            << "  [5] Lookup User Profile (Hash Table | Accounts: " << accountTable.size() << ")\n"
            << "  [6] Undo Last Resolution (Stack | Logs: " << auditStack.size() << ")\n"
            << "  [7] Inspect Data Structures (Queue / Heap / Stack / BST / Table)\n" << RESET;

        cout << RED << "  [0] Exit\n" << RESET;
        cout << CYAN << "============================================================\n" << RESET;
        cout << BLUE << "Select an option: " << RESET;

        if (!(cin >> choice))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << RED << "Invalid input. Please enter a number from 0 to 7.\n" << RESET;
            continue;
        }

        switch (choice)
        {
        case 1:
            ingestCSVIntoQueue(transactionQueue, accountTable, isIngested);
            break;

        case 2:
            // CLEAR PREVIOUS CONSOLE OUTPUT
            system("cls");

            cout << CYAN;
            cout << "============================================================" << endl;
            cout << "          FINGUARD - TRANSACTION PROCESSING                 " << endl;
            cout << "============================================================" << endl;
            cout << RESET;

            handleProcessTransactions(
                transactionQueue,
                accountTable,
                auditStack,
                transactionBST,
                alertHeap
            );
            break;

        case 3:
            resolveHighestRiskAlert(alertHeap, auditStack);
            break;

        case 4:
            searchAmountRangeBST(transactionBST);
            break;

        case 5:
            lookupUserProfile(accountTable);
            break;

        case 6:
            undoLastResolution(alertHeap, auditStack);
            break;

        case 7:
            inspectDataStructures(transactionQueue, alertHeap, auditStack, transactionBST, accountTable);
            break;

        case 0:
            cout << GREEN << "\nExiting FinGuard. Goodbye!\n" << RESET;
            break;

        default:
            cout << RED << "Invalid option. Please choose 0-7.\n" << RESET;
        }
    }

    return 0;
}