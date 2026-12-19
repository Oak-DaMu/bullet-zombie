#include "llama.h"
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <atomic>
#include <mutex>
#include <boost/asio.hpp>
#include <sqlite3.h>

using tcp = boost::asio::ip::tcp;

std::mutex              g_sock_mtx;
std::shared_ptr<tcp::socket> g_client;
std::atomic<bool>       g_client_ready(false);
std::atomic<bool> running(true);

std::string load_grammar_file(const char* path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) return {};
    std::stringstream ss;
    ss << ifs.rdbuf();
    return ss.str();
}


/**
* RAII
*/
class Database {
    sqlite3* db_ = nullptr;
public:
    explicit Database(const char* path) {
        int rc = sqlite3_open(path, &db_);
        if (rc != SQLITE_OK) {
            std::cerr << "open db failure: " << sqlite3_errmsg(db_) << std::endl;
            sqlite3_close(db_);
            db_ = nullptr;
        }
    }

    ~Database() {
        if (db_) sqlite3_close(db_);
    }

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    sqlite3* handle() const { return db_; }

    void exec(const char* sql) {
        char* errMsg = nullptr;
        int rc = sqlite3_exec(db_, sql, nullptr, nullptr, &errMsg);
        if (rc != SQLITE_OK) {
            std::cerr << "SQL ERROR: " << errMsg << std::endl;
            sqlite3_free(errMsg);
        }
    }

    void queryAll() {
        const char* sql = "SELECT id, name, age FROM users;";
        sqlite3_stmt* stmt = nullptr;

        if (sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            std::cerr << "prepare failure: " << sqlite3_errmsg(db_) << std::endl;
            return;
        }

        std::cout << "\n--- Query Results ---" << std::endl;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            int id    = sqlite3_column_int(stmt, 0);
            const char* name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            int age   = sqlite3_column_int(stmt, 2);
            std::cout << "id=" << id << " name=" << (name ? name : "NULL")
                      << " age=" << age << std::endl;
        }

        sqlite3_finalize(stmt);
    }
};

/**
* llama
*/
class CreateLlamaContext {
    const char *model_path = "path/Qwen3.5-4B-Q4_K_M.gguf";
    const char* grammar_path = "path/scene.gbnf";

    llama_context *ctx = nullptr;
    const llama_vocab *vocab = nullptr;
    llama_sampler *sampler = nullptr;
    llama_model *model = nullptr;

    std::string prompt =
        R"(<|im_start|>system
        你是一个场景解析器。把自然语言描述转成 JSON。
        映射规则：
        - 物体标识，例如 lamp_0x3F、door_0x12 → objects[].id
        - 物体类型，例如 lamp、door → objects[].type
        - 亮/灭 → objects[].state: "on" / "off"
        - 色温数字 → objects[].color_temperature_k
        - 镜头关系 → objects[].relation: { anchor_id, direction, distance_m }
        - 镜头位姿 → camera.position: [x, y, z]
        只输出 JSON，不要任何解释。
        <|im_end|>
        <|im_start|>user
        游戏场景镜头位于 (0, 1.6, 0)。玩家左手有一盏台灯 lamp_0x3F，type 是 lamp，亮着，色温 4000，方向为 left，在 door_0x12 距离镜头 1.0 米的距离位置。其他玩家左手还有一盏台灯 lamp_0x6D，type 是 lamp，灭着。
        <|im_end|>
        )";

    public:
        explicit CreateLlamaContext() {
            llama_backend_init();
        }

        ~CreateLlamaContext() {
            if (sampler) llama_sampler_free(sampler);
            if (ctx) llama_free(ctx);
            if (model) llama_model_free(model);
            llama_backend_free();
        }

        int LoadLlamaModel() {
            llama_model_params model_params = llama_model_default_params();
            model_params.n_gpu_layers = -1;

            model = llama_model_load_from_file(model_path, model_params);
            if (!model) {
                std::cerr << "Failed to load model" << std::endl;
                return 1;
            }

            vocab = llama_model_get_vocab(model);

            llama_context_params ctx_params = llama_context_default_params();
            ctx_params.n_ctx = 4096;
            ctx_params.n_batch = 512;

            ctx = llama_init_from_model(model, ctx_params);
            if (!ctx) {
                std::cerr << "Failed to create context" << std::endl;
                llama_model_free(model);
                return 1;
            }

            return 0;
        }

        void CreateGrammarSampler() {
            std::string grammar_text = load_grammar_file(grammar_path);
            llama_sampler *grammar_sampler =
                llama_sampler_init_grammar(vocab, grammar_text.c_str(), "root");
            sampler = llama_sampler_chain_init(
                llama_sampler_chain_default_params());
            llama_sampler_chain_add(sampler, grammar_sampler);
            llama_sampler_chain_add(sampler, llama_sampler_init_greedy());
        }

        int GenerateResponse() {
            int32_t n_prompt = -llama_tokenize(vocab, prompt.c_str(), (int32_t)prompt.length(), NULL, 0, true, true);
            std::vector<llama_token> tokens(n_prompt);
            llama_tokenize(vocab, prompt.c_str(), (int32_t)prompt.length(), tokens.data(), n_prompt, true, true);

            llama_batch batch = llama_batch_get_one(tokens.data(), n_prompt);
            if (llama_decode(ctx, batch)) {
                std::cerr << "Prefill failed" << std::endl;
                return 1;
            }

            std::string result;
            std::cout << "AI: ";
            for (int i = 0; i < 512; i++) {
                llama_token new_token = llama_sampler_sample(sampler, ctx, -1);

                if (llama_token_is_eog(vocab, new_token)) break;

                char buf[512];
                int32_t len = llama_token_to_piece(vocab, new_token, buf, (int32_t)sizeof(buf), 0, true);
                if (len > 0) {
                    std::cout << std::string(buf, len);

                    std::string piece(buf, len);
                    result += piece;
                }

                batch = llama_batch_get_one(&new_token, 1);
                if (llama_decode(ctx, batch)) break;
            }
            std::cout << std::endl;

            return 0;
        }

};

// =============================================================

void OpenTCPClientAsioTask() {
    try {
        boost::asio::io_context io;
        auto sock = std::make_shared<tcp::socket>(io);

        sock->connect({boost::asio::ip::make_address("127.0.0.1"),
                      static_cast<unsigned short>(8889)});
        std::cout << "connected to " << "127.0.0.1" << ":" << 8889 << std::endl;
        
        {
            std::lock_guard<std::mutex> lock(g_sock_mtx);
            g_client = sock;
        }
        g_client_ready.store(true);

        while (running.load()) std::this_thread::sleep_for(std::chrono::seconds(1));

    } catch (const std::exception& e) {
        std::cerr << "TCP error: " << e.what() << std::endl;
    }
};

void OpenTCPSrvAsioTask() {
    try {
        boost::asio::io_context srv_io;
        tcp::acceptor acceptor(srv_io, tcp::endpoint(tcp::v4(), 8989));
        std::cout << "listening on port 8989\n";

        while (running.load()) {
            tcp::socket srv_sock(srv_io);
            acceptor.accept(srv_sock);
            std::cout << "client connected\n" << std::flush;

            while (running.load()) {
                char buf[4096];
                boost::system::error_code ec;
                size_t n = srv_sock.read_some(boost::asio::buffer(buf), ec);

                if (ec || n == 0) {
                    std::cout << "client disconnected\n" << std::flush;
                    break;
                }

                std::string msg(buf, n);
                std::cout << "received: " << msg << "\n" << std::flush;
            }
        }
        
    } catch (const std::exception& e) {
        std::cerr << "server error: " << e.what() << "\n";
    }
};

void CreateDBTable() {
    Database db("demo.db");

    db.exec(
        "CREATE TABLE IF NOT EXISTS users ("
        "  id   INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  name TEXT    NOT NULL,"
        "  age  INTEGER"
        ");"
    );

    std::cout << "Table 'users' ensured to exist.\n";

    db.queryAll();
};


int main() {

    /** Boost */
    // boost::asio::thread_pool pool(2);
    // boost::asio::post(pool, OpenTCPClientAsioTask);
    // boost::asio::post(pool, OpenTCPSrvAsioTask);

    /** DB */
    // CreateDBTable();

    /** AI */
    CreateLlamaContext llamaContext;

    llamaContext.LoadLlamaModel();

    llamaContext.CreateGrammarSampler();

    llamaContext.GenerateResponse();

    while (running.load()) std::this_thread::sleep_for(std::chrono::seconds(1));

    // pool.join();

    return 0;
}