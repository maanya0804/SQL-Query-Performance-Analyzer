# SQL Query Performance Analyzer (C++ + SQLite)

## 📌 Project Overview

This project analyzes the performance of SQL queries using C++ integrated with SQLite. It focuses on understanding how query structure and indexing affect execution time and query planning.

---

## 🚀 Features

* Built a relational database using SQLite
* Implemented multiple tables (customers, products, orders, order_items)
* Generated large synthetic datasets for realistic testing
* Measured query execution time using C++
* Compared performance before and after indexing
* Analyzed query plans using `EXPLAIN QUERY PLAN`
* Compared alternate query formulations (JOIN vs IN subquery)
* Evaluated aggregation queries using GROUP BY

---

## 🛠️ Tech Stack

* C++
* SQLite (Amalgamation)
* VS Code
* GCC (MinGW / MSYS2)

---

## 📂 Database Schema

The project uses a simplified e-commerce schema:

* **customers** (customer_id, name, city)
* **products** (product_id, name, category, price)
* **orders** (order_id, customer_id, order_date)
* **order_items** (order_item_id, order_id, product_id, quantity)

---

## ⚙️ How It Works

1. Creates tables and inserts large synthetic data
2. Executes SQL queries
3. Measures execution time using C++
4. Prints query plans using:

   ```sql
   EXPLAIN QUERY PLAN
   ```
5. Applies indexing
6. Re-runs queries and compares performance

---

## 📊 Experiments Conducted

### 1. Indexing Impact

* Compared execution time before and after creating indexes
* Observed reduction in scan operations and improved lookup efficiency

### 2. Query Plan Analysis

* Used `EXPLAIN QUERY PLAN` to understand how SQLite executes queries
* Observed transitions from SCAN to SEARCH operations after indexing

### 3. Alternate Query Formulations

* Compared:

  * JOIN-based query
  * IN-subquery query
* Observed performance differences based on query structure

### 4. Aggregation Query

* Tested GROUP BY with SUM aggregation
* Observed higher execution cost due to temporary B-tree creation

---

## 📈 Sample Output

```
Before indexing: 14.32 ms
After indexing : 11.91 ms
Improvement    : 2.40 ms

JOIN query     : 6.38 ms
IN query       : 5.24 ms
Aggregation    : 22.86 ms
```

---

## 🧠 Key Learnings

* Indexing improves performance for large datasets but may introduce overhead for smaller ones
* Query structure significantly impacts execution performance
* SQLite query planner adapts execution strategy based on available indexes
* Aggregation queries are more expensive due to grouping and temporary structures

---

## ▶️ How to Run

### Step 1: Compile SQLite

```bash
gcc -c external/sqlite/sqlite3.c -o sqlite3.o
```

### Step 2: Compile Project

```bash
g++ -std=c++17 src/main.cpp src/database.cpp sqlite3.o -o app.exe
```

### Step 3: Run

```bash
./app.exe
```

---

## 🎯 Conclusion

This project demonstrates how database performance can be analyzed and optimized by studying indexing strategies and query formulations. It highlights the importance of understanding query execution plans in real-world applications.

---
