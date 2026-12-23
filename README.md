# 🏦 Digital Banking System

A console-based **Digital Banking System** developed using the C Programming Language. This project simulates essential banking operations, including account management, deposits, withdrawals, money transfers, bill payments, savings management, and administrative controls.

The system is designed to demonstrate structured programming, file handling, data management, authentication, and basic security concepts in C.

---

## 🚀 Features

### 👤 Customer Features
- Create a New Bank Account
- Secure Customer Login
- Deposit Money
- Withdraw Money
- Transfer Money Between Accounts
- Check Account Balance
- View Account Information
- Mobile Recharge
- Electricity Bill Payment
- Gas Bill Payment
- Internet Bill Payment
- Water Bill Payment
- Transaction History
- Mini Statement
- Last Transaction Receipt
- Change Account PIN
- PIN Reset System

### 💰 Savings Management
- Auto-Savings System
- Custom Savings Percentage (1%–50%)
- Savings Goal Management
- Transfer Savings Back to Main Balance
- Automatic Due Settlement

### 🔐 Security Features
- Salted PIN Hashing
- Password Protection
- Masked PIN Input
- Login Attempt Limitation
- Account Blocking System
- Panic PIN System
- Security Alert Generation
- Admin Security Monitoring

### 🛠️ Admin Features
- Admin Login Dashboard
- View All Customer Accounts
- Search Customer by Account ID
- View Total Accounts
- Activate/Deactivate Accounts
- View Security Alerts
- Clear Security Alerts
- Change Customer PIN
- Change Panic PIN
- Delete Individual Accounts
- Reset All Customer Accounts
- Change Admin Username and Password

---

## 📂 Project Structure

```text
Digital_Banking_System/
│
├── bank.h
├── part1_core.c
├── part2_customer.c
├── part3_admin_main.c
│
├── accounts.dat
├── admin.dat
│
└── bank.exe
```

### Source Code Description

| File | Description |
|---|---|
| `bank.h` | Header file containing structures, constants, and function declarations. |
| `part1_core.c` | Core functions, security, input handling, and file operations. |
| `part2_customer.c` | Customer account management and banking operations. |
| `part3_admin_main.c` | Admin dashboard and main function. |

---

## ⚙️ Technologies Used

- **Programming Language:** C
- **Compiler:** GCC / MinGW
- **IDE:** Code::Blocks / Visual Studio Code
- **Data Storage:** Binary File Handling
- **Platform:** Windows / Linux

---

## 💻 Installation & Compilation

### Step 1: Clone the Repository

```bash
git clone https://github.com/your-username/Digital_Banking_System.git
```

### Step 2: Open the Project Folder

```bash
cd Digital_Banking_System
```

### Step 3: Compile the Source Files

For Windows:

```bash
gcc part1_core.c part2_customer.c part3_admin_main.c -o bank.exe
```

For Linux:

```bash
gcc part1_core.c part2_customer.c part3_admin_main.c -o bank
```

### Step 4: Run the Application

Windows:

```bash
bank.exe
```

Linux:

```bash
./bank
```

---

## 🔑 Default Admin Login

When the system starts without an existing admin data file, the default credentials are:

| Field | Credentials |
|---|---|
| Username | `admin` |
| Password | `admin123` |

**Note:** Change the default admin password after the first login.

---

## 💾 Data Storage

The system uses binary files to store information.

- `accounts.dat` – Stores customer account information, balances, savings data, and transaction records.
- `admin.dat` – Stores administrator authentication information.

These files are automatically created and updated by the application.

---

## 🔒 Security Disclaimer

This project implements basic security concepts such as salted hashing, masked PIN input, login attempt restrictions, and panic alerts.

However, it is an academic demonstration, not a production-ready banking application. The custom hashing implementation is not a modern password-hashing standard.

Do not use real banking credentials or sensitive customer information with this application.

---

## 🎯 Project Objectives

- To demonstrate practical implementation of C programming.
- To understand structures and modular programming.
- To implement file handling for persistent data storage.
- To develop a menu-driven banking application.
- To practice authentication and basic security concepts.
- To simulate real-world banking operations.

---

## ⚠️ Limitations

- Console-based
