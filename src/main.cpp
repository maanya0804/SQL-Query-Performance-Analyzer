#include <iostream>
#include <chrono>
#include <string>
#include "database.h"

using namespace std;
using namespace std::chrono;

double runAndMeasure(sqlite3* db, const string& query) {
    sqlite3_stmt* stmt = nullptr;

    auto start = high_resolution_clock::now();

    int rc = sqlite3_prepare_v2(db, query.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        cerr << "Prepare failed: " << sqlite3_errmsg(db) << endl;
        return -1;
    }

    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        // just execute fully
    }

    if (rc != SQLITE_DONE) {
        cerr << "Execution failed: " << sqlite3_errmsg(db) << endl;
        sqlite3_finalize(stmt);
        return -1;
    }

    auto end = high_resolution_clock::now();
    sqlite3_finalize(stmt);

    duration<double, milli> elapsed = end - start;
    return elapsed.count();
}

void printQueryPlan(sqlite3* db, const string& query) {
    sqlite3_stmt* stmt = nullptr;
    string eqpQuery = "EXPLAIN QUERY PLAN " + query;

    int rc = sqlite3_prepare_v2(db, eqpQuery.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        cerr << "Failed to prepare query plan: " << sqlite3_errmsg(db) << endl;
        return;
    }

    cout << "\nQuery Plan:\n";
    while ((rc = sqlite3_step(stmt)) == SQLITE_ROW) {
        int id = sqlite3_column_int(stmt, 0);
        int parent = sqlite3_column_int(stmt, 1);
        int notused = sqlite3_column_int(stmt, 2);
        const unsigned char* detail = sqlite3_column_text(stmt, 3);

        cout << "id=" << id
             << ", parent=" << parent
             << ", aux=" << notused
             << ", detail=" << detail << endl;
    }

    sqlite3_finalize(stmt);
}

int main() {
    Database db;

    if (!db.open("data/perf_analyzer.db")) {
        cout << "Could not open database." << endl;
        return 1;
    }

    cout << "Database opened successfully.\n";

    db.execute("DROP TABLE IF EXISTS order_items;");
    db.execute("DROP TABLE IF EXISTS orders;");
    db.execute("DROP TABLE IF EXISTS products;");
    db.execute("DROP TABLE IF EXISTS customers;");

    db.execute(R"(
        CREATE TABLE customers (
            customer_id INTEGER PRIMARY KEY,
            name TEXT,
            city TEXT
        );
    )");

    db.execute(R"(
        CREATE TABLE products (
            product_id INTEGER PRIMARY KEY,
            name TEXT,
            category TEXT,
            price REAL
        );
    )");

    db.execute(R"(
        CREATE TABLE orders (
            order_id INTEGER PRIMARY KEY,
            customer_id INTEGER,
            order_date TEXT
        );
    )");

    db.execute(R"(
        CREATE TABLE order_items (
            order_item_id INTEGER PRIMARY KEY,
            order_id INTEGER,
            product_id INTEGER,
            quantity INTEGER
        );
    )");

    cout << "Tables created successfully.\n";

    db.execute("BEGIN TRANSACTION;");

    for (int i = 1; i <= 1000; i++) {
        string city = (i % 2 == 0) ? "Delhi" : "Mumbai";
        string sql = "INSERT INTO customers (name, city) VALUES ('Customer" + to_string(i) + "','" + city + "');";
        db.execute(sql);
    }

    for (int i = 1; i <= 500; i++) {
        string category = (i % 2 == 0) ? "Electronics" : "Books";
        string sql = "INSERT INTO products (name, category, price) VALUES ('Product" + to_string(i) + "','" + category + "'," + to_string(100 + i) + ");";
        db.execute(sql);
    }

    for (int i = 1; i <= 5000; i++) {
        int customerId = (i % 1000) + 1;
        string sql = "INSERT INTO orders (customer_id, order_date) VALUES (" + to_string(customerId) + ",'2026-01-01');";
        db.execute(sql);
    }

    for (int i = 1; i <= 10000; i++) {
        int orderId = (i % 5000) + 1;
        int productId = (i % 500) + 1;
        int quantity = (i % 5) + 1;
        string sql = "INSERT INTO order_items (order_id, product_id, quantity) VALUES (" +
                     to_string(orderId) + "," + to_string(productId) + "," + to_string(quantity) + ");";
        db.execute(sql);
    }

    db.execute("COMMIT;");

    cout << "Large sample data inserted.\n";

    sqlite3* handle = db.getHandle();

    string testQuery = R"(
        SELECT c.name, p.name, oi.quantity
        FROM customers c
        JOIN orders o ON c.customer_id = o.customer_id
        JOIN order_items oi ON o.order_id = oi.order_id
        JOIN products p ON oi.product_id = p.product_id
        WHERE c.city = 'Delhi';
    )";

    cout << "\n--- BEFORE INDEXING ---\n";
    double beforeTime = runAndMeasure(handle, testQuery);
    cout << "Execution time: " << beforeTime << " ms\n";
    printQueryPlan(handle, testQuery);

    db.execute("CREATE INDEX idx_customers_city ON customers(city);");
    db.execute("CREATE INDEX idx_orders_customer_id ON orders(customer_id);");
    db.execute("CREATE INDEX idx_order_items_order_id ON order_items(order_id);");
    db.execute("CREATE INDEX idx_order_items_product_id ON order_items(product_id);");

    cout << "\nIndexes created.\n";

    cout << "\n--- AFTER INDEXING ---\n";
    double afterTime = runAndMeasure(handle, testQuery);
    cout << "Execution time: " << afterTime << " ms\n";
    printQueryPlan(handle, testQuery);

double diff = beforeTime - afterTime;

cout << "\n";

if (diff > 0)
    cout << "Performance improvement: " << diff << " ms\n";
else
    cout << "Performance change (overhead): " << diff << " ms\n";
    
        string joinQuery = R"(
        SELECT DISTINCT c.name
        FROM customers c
        JOIN orders o ON c.customer_id = o.customer_id
        WHERE o.order_date = '2026-01-01';
    )";

    string inQuery = R"(
        SELECT name
        FROM customers
        WHERE customer_id IN (
            SELECT customer_id
            FROM orders
            WHERE order_date = '2026-01-01'
        );
    )";

    cout << "\n--- ALTERNATE QUERY FORMULATION COMPARISON ---\n";

    double joinTime = runAndMeasure(handle, joinQuery);
    cout << "\nJOIN query time: " << joinTime << " ms\n";
    printQueryPlan(handle, joinQuery);

        

    double inTime = runAndMeasure(handle, inQuery);
    cout << "\nIN-subquery time: " << inTime << " ms\n";
    printQueryPlan(handle, inQuery);

    string aggQuery = R"(
        SELECT p.category, SUM(oi.quantity * p.price) AS total_sales
        FROM products p
        JOIN order_items oi ON p.product_id = oi.product_id
        GROUP BY p.category;
    )";

    cout << "\n--- AGGREGATION QUERY ---\n";
    double aggTime = runAndMeasure(handle, aggQuery);
    cout << "Aggregation query time: " << aggTime << " ms\n";
    printQueryPlan(handle, aggQuery);

    cout << "\n========== SUMMARY ==========\n";
cout << "Before indexing: " << beforeTime << " ms\n";
cout << "After indexing : " << afterTime << " ms\n";
cout << "Improvement    : " << (beforeTime - afterTime) << " ms\n";
cout << "JOIN query     : " << joinTime << " ms\n";
cout << "IN query       : " << inTime << " ms\n";
cout << "Aggregation    : " << aggTime << " ms\n";

    db.close();
    return 0;
}