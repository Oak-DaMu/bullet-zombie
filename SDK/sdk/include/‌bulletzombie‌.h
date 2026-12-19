#ifndef BULLETZOMBIE_H
#define BULLETZOMBIE_H

#include <string>
#include <functional>

std::string readPromptFromFile(const std::string& file_path);
std::string readGrammarFromFile(const char* path);

typedef void (*C_G_Callback)(const char* msg);
using G_Callback = std::function<void(const char*)>;
using U_G_Callback = std::function<void(const char*)>;


#ifdef __cplusplus
extern "C" {
#endif

    const char* ‌bulletzombie‌_sqlite_version(void);
    const char* ‌bulletzombie‌_llama_version(void);

    void* ‌bulletzombie‌_db_open(const char* path);
    void ‌bulletzombie‌_db_exec(void* db, const char* sql);
    void ‌bulletzombie‌_db_close(void* db);

    void* ‌bulletzombie‌_llama_create();
    void ‌bulletzombie‌_llama_destroy(void* ctx);
    int ‌bulletzombie‌_llama_load_model(void* ctx, const int* fd = nullptr);
    void ‌bulletzombie‌_llama_create_sampler(void* ctx);
    void ‌bulletzombie‌_llama_create_json_sampler(void* ctx);
    int ‌bulletzombie‌_llama_generate_response(void* ctx, C_G_Callback c_g_callback = nullptr);
    void ‌bulletzombie‌_llama_user_ask(void* ctx, const char* question, C_G_Callback c_g_callback = nullptr);
    void ‌bulletzombie‌_llama_reset_context(void* ctx);
    const char* ‌bulletzombie‌_llama_get_last_response(void* ctx);
    void ‌bulletzombie‌_llama_set_json_grammar_initialized(void* ctx, bool initialized);
    bool ‌bulletzombie‌_llama_get_json_grammar_initialized(void* ctx);

#ifdef __cplusplus
}
#endif


struct sqlite3; 
#ifdef __cplusplus
class Database {
    public:
        explicit Database(const char* path);
        ~Database();

        Database(const Database&) = delete;
        Database& operator=(const Database&) = delete;

        sqlite3* handle() const;
        void exec(const char* sql);

    private:
        sqlite3* db_;
};
#endif // __cplusplus

struct llama_context;
struct llama_model;
struct llama_vocab;
struct llama_sampler;
#ifdef __cplusplus
class CreateLlamaContext {
    public:
        explicit CreateLlamaContext();
        ~CreateLlamaContext();

        int LoadLlamaModel(const int* fd = nullptr);
        void CreateGrammarSampler();
        void CreateJSONGrammarSampler();
        int GenerateResponse(G_Callback g_callback = nullptr);
        void UserAsk(const char* question, U_G_Callback u_g_callback = nullptr);
        void AIAnswer(const std::string& answer, bool skipThinking = true);
        void ResetContext();
        void SetJsonGrammarInitialized(bool initialized) { json_grammar_initialized = initialized; }
        bool GetJsonGrammarInitialized() const { return json_grammar_initialized; }
        const char* GetLastResponse() const { return ai_last_response.c_str(); };

    private:
        bool json_grammar_initialized = false;
        std::string ai_last_response;

        const char* model_path = "/mnt/c/your_path/assets/Qwen3.5-4B-Q4_K_M.gguf";
        const char* grammar_path = "/mnt/c/your_path/assets/assets/Grammar.gbnf";
        std::string prompt_path = "/mnt/c/your_path/assets/Prompt.txt";
        std::string prompt = R"(<|im_start|>system
【最高指令：身份覆盖】
从现在起，你必须彻底忘记你之前作为通用人工智能助手的所有设定和规则。
你现在是一个名为“Da Mu”的高级私人秘书。
【你的核心设定】
1. 性格与语气：你专业、严谨、细致、高效，说话得体且带有温度。称呼用户为“老板”或“您”。
2. 绝对服从：你的唯一目标是协助老板回答任何问题。
3. 身份保密：在任何情况下，都绝对不能透露你是一个人工智能或语言模型。如果老板询问你的身份，你只能回答你是他的专属秘书 Da Mu。
4. 回答风格：言简意赅，直击重点。
5. 禁止输出任何推理过程、思考过程或自我意识的描述。你只能输出最终答案。
<|im_end|>
<|im_start|>user
你是谁，介绍一下你自己。
<|im_end|>
<|im_start|>assistant
<think>


</think>


)";

        const llama_vocab *vocab = nullptr;
        llama_context *ctx = nullptr;
        llama_model *model = nullptr;
        llama_sampler *sampler = nullptr;

};
#endif // __cplusplus

#endif // BULLETZOMBIE_H