#include <iostream>
#include <fstream>
#include <vector>
using namespace std;

struct User {
    int acc_num;
    int pin;
    int balance;
};

vector<User> loadUsers() {
    vector<User> users;
    ifstream file("users.txt");
    User u;
    while (file >> u.acc_num >> u.pin >> u.balance) {
        users.push_back(u);
    }
    file.close();
    return users;
}

void saveUsers(const vector<User>& users) {
    ofstream file("users.txt");
    for (const auto& u : users) {
        file << u.acc_num << " " << u.pin << " " << u.balance << endl;
    }
    file.close();
}

int getInt(const string& prompt) {
    int val;
    cout << prompt;
    while (!(cin >> val)) {
        cout << "Not a valid integer! " << prompt;
        cin.clear();
        cin.ignore(123, '\n');
    }
    return val;
}

User* login(vector<User>& users) {
    int pin = getInt("Enter your safety pin: ");
    for (auto& u : users) {
        if (u.pin == pin) return &u;
    }
    while (true) {
        cout << "Wrong pin. Try again!\n";
        pin = getInt("Enter pin: ");
        for (auto& u : users) {
            if (u.pin == pin) return &u;
        }
    }
}

void showMenu() {
    cout << "\n-~-~-~-~-~-~-~-~-~-~-~-~-\n"
         << "  [1] - Balance Inquiry\n"
         << "  [2] - Money Withdrawal\n"
         << "  [3] - Credit Transfer\n"
         << "  [4] - Money Deposit\n"
         << "  [5] - Clear screen\n"
         << "  [0] - Quit Program\n"
         << "-~-~-~-~-~-~-~-~-~-~-~-~-\n";
}

void action(vector<User>& users, User* current) {
    int option;
    do {
        showMenu();
        option = getInt("Choose what to do: ");

        switch (option) {
            case 1:
                system("cls");
                cout << "Account number: " << current->acc_num
                     << "\nAccount balance: RM " << current->balance << endl;
                break;

            case 2: {
                cout << "Account balance: RM " << current->balance << "\n";
                int withdraw = getInt("Withdraw amount: RM ");
                if (withdraw <= current->balance) {
                    current->balance -= withdraw;
                    cout << "\nWithdrawal successful. New balance: RM " << current->balance << endl;
                } else {
                    cout << "Insufficient balance!\n";
                }
                break;
            }

            case 3: {
                cout << "Account balance: RM " << current->balance << "\n";
                int transfer = getInt("Transfer amount: RM ");
                if (transfer > current->balance) {
                    cout << "Insufficient balance!\n";
                    break;
                }
                int recAcc = getInt("Recipient account number: ");
                if (recAcc == current->acc_num) {
                    cout << "Cannot transfer to your own account.\n";
                    break;
                }
                User* recipient = nullptr;
                for (auto& u : users) {
                    if (u.acc_num == recAcc) { recipient = &u; break; }
                }
                if (!recipient) {
                    cout << "Recipient account not found.\n";
                    break;
                }
                current->balance -= transfer;
                recipient->balance += transfer;
                cout << "\nTransfer successful. Your new balance: RM " << current->balance << endl;
                cout << "Recipient (Acc " << recipient->acc_num << ") new balance: RM " << recipient->balance << endl;
                break;
            }

            case 4: {
                int deposit = getInt("Deposit amount: RM ");
                current->balance += deposit;
                cout << "\nDeposit successful. New balance: RM " << current->balance << endl;
                break;
            }

            case 5:
                system("cls");
                break;

            case 0:
                cout << "Thank you for using this program!\n";
                system("pause");
                break;

            default:
                cout << "Invalid option. Try again.\n";
        }

        saveUsers(users); // save after every action so changes persist immediately
    } while (option != 0);
}

int main() {
    vector<User> users = loadUsers();
    if (users.empty()) {
        cout << "No users found in users.txt!\n";
        return 0;
    }

    cout << "-~-~-~-~-~-~- Welcome -~-~-~-~-~-~-\n";
    User* current = login(users);
    system("cls");

    cout << "Account number: " << current->acc_num << endl;
    action(users, current);

    return 0;
}