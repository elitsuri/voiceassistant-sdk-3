// VoiceAssistant SDK 3 - C++ REST API Backend
#include <iostream>
#include <string>
#include <memory>
#include <pqxx/pqxx>
#include <httplib.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

class Database {
private:
    std::unique_ptr<pqxx::connection> conn;
public:
    Database(const std::string& connStr) {
        conn = std::make_unique<pqxx::connection>(connStr);
        initSchema();
    }

    void initSchema() {
        pqxx::work txn(*conn);
        txn.exec(R"(
            CREATE TABLE IF NOT EXISTS users (
                id SERIAL PRIMARY KEY,
                email VARCHAR(255) UNIQUE NOT NULL,
                full_name VARCHAR(255),
                hashed_password VARCHAR(255) NOT NULL,
                is_active BOOLEAN DEFAULT TRUE,
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
            );
            CREATE TABLE IF NOT EXISTS items (
                id SERIAL PRIMARY KEY,
                title VARCHAR(255) NOT NULL,
                description TEXT,
                owner_id INTEGER REFERENCES users(id),
                created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
            );
        )");
        txn.commit();
    }

    json getItems() {
        pqxx::work txn(*conn);
        auto result = txn.exec("SELECT id, title, description, created_at FROM items");
        json items = json::array();
        for (auto row : result) {
            items.push_back({
                {"id", row[0].as<int>()},
                {"title", row[1].as<std::string>()},
                {"description", row[2].as<std::string>()},
                {"created_at", row[3].as<std::string>()}
            });
        }
        return items;
    }

    json createItem(const std::string& title, const std::string& desc) {
        pqxx::work txn(*conn);
        auto result = txn.exec_params(
            "INSERT INTO items (title, description) VALUES ($1, $2) RETURNING id, title, description, created_at",
            title, desc
        );
        txn.commit();
        auto row = result[0];
        return {
            {"id", row[0].as<int>()},
            {"title", row[1].as<std::string>()},
            {"description", row[2].as<std::string>()},
            {"created_at", row[3].as<std::string>()}
        };
    }

    void deleteItem(int id) {
        pqxx::work txn(*conn);
        txn.exec_params("DELETE FROM items WHERE id = $1", id);
        txn.commit();
    }
};

int main() {
    std::string dbUrl = std::getenv("DATABASE_URL") ? std::getenv("DATABASE_URL")
        : "postgresql://appuser:apppass@localhost:5432/app_db";

    Database db(dbUrl);
    httplib::Server svr;

    svr.Get("/api/v1/items", [&](const httplib::Request&, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_content(db.getItems().dump(), "application/json");
    });

    svr.Post("/api/v1/items", [&](const httplib::Request& req, httplib::Response& res) {
        auto body = json::parse(req.body);
        auto item = db.createItem(body["title"], body.value("description", ""));
        res.set_header("Access-Control-Allow-Origin", "*");
        res.status = 201;
        res.set_content(item.dump(), "application/json");
    });

    svr.Delete(R"(/api/v1/items/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        int id = std::stoi(req.matches[1]);
        db.deleteItem(id);
        res.set_header("Access-Control-Allow-Origin", "*");
        res.status = 204;
    });

    std::cout << "VoiceAssistant SDK 3 server running on http://localhost:8080" << std::endl;
    svr.listen("0.0.0.0", 8080);
    return 0;
}
