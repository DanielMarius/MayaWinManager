#include <winsock2.h>
#include "maya_agent.h"
#include "maya_agent_public_catalog.h"
#include <atomic>
#include <iostream>

// Optional public network test. It sends no credentials and never calls Maya.
int main()
{
    std::atomic<HINTERNET> active{nullptr};
    const std::atomic_bool cancelled{false};
    int passed = 0, failed = 0;
    for (const auto &schema : maya_agent_public_catalog::ToolSchemas())
    {
        const auto name = schema["function"]["name"].get<std::string>();
        const bool search = name.find("_search") != std::string::npos;
        const bool hf = name.rfind("huggingface_", 0) == 0;
        const std::string repo = !hf ? "microsoft/terminal" : name.find("dataset") != std::string::npos
            ? "HuggingFaceFW/fineweb" : name.find("space") != std::string::npos
            ? "HuggingFaceH4/zephyr-chat" : "Qwen/Qwen3-32B";
        Json args = {{search ? "query" : "repository", search ? (hf ? "Qwen" : "terminal") : repo}};
        if (name == "github_issue_read" || name == "github_pull_request_read" || name == "github_issue_comments")
            args["number"] = 1;
        if (name == "github_file_read") args["path"] = "README.md";
        try
        {
            const auto response = maya_agent_public_catalog::Execute(name, args, active, cancelled);
            if (response.size() < 60) throw std::runtime_error("Empty result.");
            std::cout << name << " passed\n"; ++passed;
        }
        catch (const std::exception &error)
        {
            std::cout << name << " failed: " << error.what() << '\n'; ++failed;
        }
    }
    std::cout << passed << " public calls passed, " << failed << " failed.\n";
    return failed ? 1 : 0;
}
