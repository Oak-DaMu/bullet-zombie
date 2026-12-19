#include <cstdio>
#include <iostream>
#include <vector>
#include <string>
#include <functional>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include "‌bulletzombie‌.h"


#ifdef _WIN32
#include <io.h>
#include <process.h>

#define dup _dup
#define close _close
#define snprintf _snprintf
#else
#include <unistd.h>
#endif

extern "C" {
    #include "llama.h"
    #include "sqlite3.h"
    #include "sqlite-vec.h"
}

std::string readGrammarFromFile(const char* path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) return {};
    std::stringstream ss;
    ss << ifs.rdbuf();
    return ss.str();
}

std::string readPromptFromFile(const std::string& file_path) {

    std::ifstream file(file_path, std::ios::in | std::ios::binary);
    
    if (!file.is_open()) {
        throw std::runtime_error("Err: Could not open file" + file_path);
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

typedef void (*C_G_Callback)(const char* msg);
using G_Callback = std::function<void(const char*)>;
using U_G_Callback = std::function<void(const char*)>;

Database::Database(const char* path) : db_(nullptr) {

    sqlite3_auto_extension((void(*)())sqlite3_vec_init);

    int rc = sqlite3_open(path, &db_);
    if (rc != SQLITE_OK) {
        std::cerr << "Open DB Failure: " << sqlite3_errmsg(db_) << std::endl;
        sqlite3_close(db_);
        db_ = nullptr;
    }
}
Database::~Database() {
    if (db_) sqlite3_close(db_);
}
sqlite3* Database::handle() const { 
    return db_; 
}
void Database::exec(const char* sql) {
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        std::cerr << "SQL ERROR: " << errMsg << std::endl;
        sqlite3_free(errMsg);
    }
}

CreateLlamaContext::CreateLlamaContext() {
    model = nullptr;
    ctx = nullptr;
    vocab = nullptr;
    sampler = nullptr;
}
CreateLlamaContext::~CreateLlamaContext() {
    if (sampler) llama_sampler_free(sampler);
    if (ctx) llama_free(ctx);
    if (model) llama_model_free(model);
    llama_backend_free();
}
int CreateLlamaContext::LoadLlamaModel(const int* fd) {
    
    llama_model_params model_params = llama_model_default_params();
    model_params.n_gpu_layers = -1;
    model_params.split_mode = LLAMA_SPLIT_MODE_LAYER;

    if (fd == nullptr) {
        model = llama_model_load_from_file(model_path, model_params);
    } else {
        // Android
        int dup_fd = dup(*fd);
        if (dup_fd < 0) {
            std::cerr << "Failed to duplicate file descriptor" << std::endl;
            return 1;
        }

        char appModelPath[64];
        snprintf(appModelPath, sizeof(appModelPath), "/proc/self/fd/%d", dup_fd);

        model = llama_model_load_from_file(appModelPath, model_params);
    }
    
    if (!model) {
        std::cerr << "Failed to load model" << std::endl;
        return 1;
    }

    vocab = llama_model_get_vocab(model);

    llama_context_params ctx_params = llama_context_default_params();
    ctx_params.n_ctx = 4096;
    ctx_params.n_batch = 1024;

    ctx = llama_init_from_model(model, ctx_params);
    if (!ctx) {
        std::cerr << "Failed to create context" << std::endl;
        llama_model_free(model);
        return 1;
    }

    return 0;
}
void CreateLlamaContext::CreateGrammarSampler() {

    sampler = llama_sampler_chain_init(
        llama_sampler_chain_default_params());

    llama_sampler_chain_add(sampler, llama_sampler_init_top_k(40));
    llama_sampler_chain_add(sampler, llama_sampler_init_top_p(0.95f, 1));
    llama_sampler_chain_add(sampler, llama_sampler_init_temp(0.7f));
    llama_sampler_chain_add(sampler, llama_sampler_init_dist(LLAMA_DEFAULT_SEED));

}
void CreateLlamaContext::CreateJSONGrammarSampler() {
    // JSON
    if (sampler) {
        llama_sampler_free(sampler);
        sampler = nullptr;
    }

    std::string grammar_text = readGrammarFromFile(grammar_path);
    llama_sampler *grammar_sampler =
        llama_sampler_init_grammar(vocab, grammar_text.c_str(), "root");

    sampler = llama_sampler_chain_init(
        llama_sampler_chain_default_params());
        
    llama_sampler_chain_add(sampler, grammar_sampler);
    llama_sampler_chain_add(sampler, llama_sampler_init_greedy());
}
int CreateLlamaContext::GenerateResponse(G_Callback g_callback) {

    // load prompt txt file
    try {
        if (prompt.empty()) {
            prompt = readPromptFromFile(prompt_path);
        }
        
        std::cout << "=== [Da Mu] Say: Successfully loaded Prompt File ===" << std::endl;
        std::cout << prompt << std::endl;
        std::cout << "=========================" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }

    int32_t n_prompt = -llama_tokenize(vocab, prompt.c_str(), (int32_t)prompt.length(), NULL, 0, true, true);
    std::vector<llama_token> tokens(n_prompt);
    llama_tokenize(vocab, prompt.c_str(), (int32_t)prompt.length(), tokens.data(), n_prompt, true, true);

    llama_batch batch = llama_batch_get_one(tokens.data(), n_prompt);
    if (llama_decode(ctx, batch)) {
        std::cerr << "Prefill failed" << std::endl;
        return 1;
    }

    std::string result;
    // std::cout << "AI: ";
    for (int i = 0; i < 512; i++) {
        llama_token new_token = llama_sampler_sample(sampler, ctx, -1);

        if (llama_token_is_eog(vocab, new_token)) break;

        char buf[512];
        int32_t len = llama_token_to_piece(vocab, new_token, buf, (int32_t)sizeof(buf), 0, true);
        if (len > 0) {
            // std::cout << std::string(buf, len);

            std::string piece(buf, len);
            result += piece;

            const char* piece_str = piece.c_str();

            if (!json_grammar_initialized) {
                g_callback(piece_str);
            } 
        }

        batch = llama_batch_get_one(&new_token, 1);
        if (llama_decode(ctx, batch)) break;
    }
    // std::cout << std::endl;

    AIAnswer(result, true);

    ai_last_response = result;

    return 0;
}
void CreateLlamaContext::UserAsk(const char* question, U_G_Callback u_g_callback) {

    prompt += "<|im_start||>user\n";
    prompt += question;
    prompt += "<|im_end|>\n";

    prompt += "<|im_start|>assistant\n";

    GenerateResponse([u_g_callback](const char* msg) {
        u_g_callback(msg);
    });

}
void CreateLlamaContext::AIAnswer(const std::string& answer, bool skipThinking) {

    prompt += answer;
    prompt += "<|im_end|>\n";

    if (skipThinking) {
        prompt += "<think>\n\n</think>\n\n";
    }
}
void CreateLlamaContext::ResetContext() {
    if (!model) return;

    if (ctx) {
        llama_free(ctx);
        ctx = nullptr;
    }

    llama_context_params ctx_params = llama_context_default_params();
    ctx_params.n_ctx = 4096;
    ctx_params.n_batch = 1024;

    ctx = llama_init_from_model(model, ctx_params);
    if (!ctx) {
        std::cerr << "Failed to recreate context during reset" << std::endl;
    }

    prompt.clear();
    
    // load prompt txt file
    try {
        if (prompt.empty()) {
            prompt = readPromptFromFile(prompt_path);
        }

        std::cout << "=== [Da Mu] Say: Successfully loaded Prompt File ===" << std::endl;
        std::cout << prompt << std::endl;
        std::cout << "=========================" << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
    }
}


extern "C" {

    void* ‌bulletzombie‌_db_open(const char* path) {
        return new Database(path);
    }
    void ‌bulletzombie‌_db_exec(void* db, const char* sql) {
        if (db) static_cast<Database*>(db)->exec(sql);
    }
    void ‌bulletzombie‌_db_close(void* db) {
        delete static_cast<Database*>(db);
    }
    const char* ‌bulletzombie‌_sqlite_version(void) {
        return sqlite3_libversion();
    }
    const char* ‌bulletzombie‌_llama_version(void) {
        return llama_print_system_info();
    }

    void* ‌bulletzombie‌_llama_create() {
        return new CreateLlamaContext();
    }
    void ‌bulletzombie‌_llama_destroy(void* ctx) {
        delete static_cast<CreateLlamaContext*>(ctx);
    }
    int ‌bulletzombie‌_llama_load_model(void* ctx, const int* fd) {
        if (ctx) return static_cast<CreateLlamaContext*>(ctx)->LoadLlamaModel(fd);
        return -1;
    }
    void ‌bulletzombie‌_llama_create_sampler(void* ctx) {
        if (ctx) static_cast<CreateLlamaContext*>(ctx)->CreateGrammarSampler();
    }
    void ‌bulletzombie‌_llama_create_json_sampler(void *ctx) {
        if (ctx) static_cast<CreateLlamaContext*>(ctx)->CreateJSONGrammarSampler();
    }
    int ‌bulletzombie‌_llama_generate_response(void* ctx, C_G_Callback c_g_callback) {
        if (ctx) return static_cast<CreateLlamaContext*>(ctx)->GenerateResponse([c_g_callback](const char* msg) {
            c_g_callback(msg);
        });
        return -1;
    }
    void ‌bulletzombie‌_llama_user_ask(void* ctx, const char* question, C_G_Callback c_g_callback) {
        if (ctx) static_cast<CreateLlamaContext*>(ctx)->UserAsk(question, [c_g_callback](const char* msg) {
            c_g_callback(msg);
        });
    }
    void ‌bulletzombie‌_llama_reset_context(void* ctx) {
        if (ctx) static_cast<CreateLlamaContext*>(ctx)->ResetContext();
    }
    const char* ‌bulletzombie‌_llama_get_last_response(void* ctx) {
        if (ctx) return static_cast<CreateLlamaContext*>(ctx)->GetLastResponse();
        return nullptr;
    }
    void ‌bulletzombie‌_llama_set_json_grammar_initialized(void* ctx, bool initialized) {
        if (ctx) static_cast<CreateLlamaContext*>(ctx)->SetJsonGrammarInitialized(initialized);
    }
    bool ‌bulletzombie‌_llama_get_json_grammar_initialized(void* ctx) {
        if (ctx) return static_cast<CreateLlamaContext*>(ctx)->GetJsonGrammarInitialized();
    }

}