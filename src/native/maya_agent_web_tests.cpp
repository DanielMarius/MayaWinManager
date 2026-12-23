#include <winsock2.h>
#include <ws2tcpip.h>
#include "maya_agent.h"
#include "maya_agent_search.h"
#include "maya_agent_web.h"
#include "maya_agent_images.h"
#include "maya_agent_webview.h"
#include <atomic>
#include <cassert>
#include <iostream>
#include <string>

int main(int argc, char **argv)
{
    using namespace maya_agent_search;
    assert(maya_agent_browser::ToolSchemas(false).size() == 4);
    assert(maya_agent_browser::ToolSchemas(true).size() == 5);
    assert(maya_agent_browser::ArgumentsValid("browser_navigate", Json{{"url", "https://example.com"}}));
    assert(!maya_agent_browser::ArgumentsValid("browser_navigate", Json{{"url", "https://localhost/"}}));
    assert(!maya_agent_browser::ArgumentsValid("browser_type", Json{{"index", 100}, {"text", "test"}}));
    assert(maya_agent_browser::ArgumentsValid("browser_type", Json{{"index", 0}, {"text", "test"}}));
    using namespace maya_agent_browser;
    assert(ResourceAllowed(COREWEBVIEW2_WEB_RESOURCE_CONTEXT_SCRIPT, L"GET", false, false));
    assert(ResourceAllowed(COREWEBVIEW2_WEB_RESOURCE_CONTEXT_FETCH, L"GET", true, false));
    assert(!ResourceAllowed(COREWEBVIEW2_WEB_RESOURCE_CONTEXT_FETCH, L"GET", false, false));
    assert(!ResourceAllowed(COREWEBVIEW2_WEB_RESOURCE_CONTEXT_FETCH, L"POST", true, false));
    assert(ResourceAllowed(COREWEBVIEW2_WEB_RESOURCE_CONTEXT_DOCUMENT, L"POST", true, true));
    assert(!ResourceAllowed(COREWEBVIEW2_WEB_RESOURCE_CONTEXT_FETCH, L"POST", false, true));
    assert(!ResourceAllowed(COREWEBVIEW2_WEB_RESOURCE_CONTEXT_WEBSOCKET, L"GET", true, true));
    assert(maya_agent_catalog::RequiresPerCallApproval(maya_agent_catalog::Kind::web, "browser_click"));
    assert(maya_agent_catalog::RequiresPerCallApproval(maya_agent_catalog::Kind::web, "browser_type"));
    assert(!maya_agent_catalog::RequiresPerCallApproval(maya_agent_catalog::Kind::web, "browser_navigate"));
    const Json interactivePage = Json::array({Json{{"role", "user"}, {"content", "Click the link at https://example.com/Case"}}});
    assert(MayaAgentRequiredBuiltInToolForPrompt(interactivePage) == "browser_navigate");
    assert(MayaAgentRequiredBuiltInToolArguments(interactivePage, "browser_navigate")["url"] == "https://example.com/Case");
    const auto releaseHtml = R"HTML(<html><header>Site menu</header><main><nav>Repository menu</nav>
        <DIV data-note="a > b" data-test-selector="body-content"><p>Hotfix for <b>GLM</b>.</p>
        <div>Fixed speed &amp; latency.</div><SCRIPT>fake &lt;div&gt; content</SCRIPT></DIV>
        <aside>Downloads</aside></main><footer>Footer</footer></html>)HTML";
    const auto releaseText = MayaAgentReadableHtml(releaseHtml);
    assert(releaseText.find("Hotfix for GLM") != std::string::npos);
    assert(releaseText.find("Fixed speed & latency.") != std::string::npos);
    assert(releaseText.find("menu") == std::string::npos);
    assert(releaseText.find("fake") == std::string::npos);
    assert(MayaAgentReadableHtml("<nav>Menu</nav><main><p>Useful text</p><footer>Footer</footer></main>") == "Useful text");
    assert(MayaAgentReadableHtml("<main>Outer <article>Article text</article></main>") == "Article text");
    assert(MayaAgentReadableHtml("<p>Plain page &amp; text</p>") == "Plain page & text");

    assert(EncodeQuery("Maya tool? x") == "Maya%20tool%3F%20x");
    SYSTEMTIME newsDate{}; newsDate.wYear = 2026; newsDate.wMonth = 12; newsDate.wDay = 16;
    std::tm newsTime{}; newsTime.tm_year = 126; newsTime.tm_mon = 11; newsTime.tm_mday = 16; newsTime.tm_hour = 14;
    const auto newsNow = _mkgmtime(&newsTime);
    assert(MayaAgentIsNewsQuery("What are the news today in Romania?"));
    assert(MayaAgentBingNewsQuery("What are the news today in Romania?", newsDate) == "romania news December 16 2026");
    assert(MayaAgentBingNewsQuery("What are the news today in Romania? Search for recent articles and cite their dates and URLs.", newsDate) ==
           "romania news December 16 2026");
    assert(MayaAgentNewsIsRecent("Wed, 16 Dec 2026 06:00:00 GMT", newsNow));
    assert(!MayaAgentNewsIsRecent("Sat, 12 Dec 2026 06:00:00 GMT", newsNow));
    assert(!MayaAgentNewsIsRecent("not a date", newsNow));
    const auto newsUrl = MayaAgentNewsPublisherUrl("http://www.bing.com/news/apiclick.aspx?x=1&url=https%3A%2F%2Fexample.com%2Fromania");
    assert(newsUrl == "https://example.com/romania");
    const auto newsFixture = R"XML(<rss><channel>
      <item><title>Romania budget vote</title><link>http://www.bing.com/news/apiclick.aspx?x=1&amp;url=https%3A%2F%2Fexample.com%2Fromania</link><description>Romania news</description><pubDate>Wed, 16 Dec 2026 06:00:00 GMT</pubDate></item>
      <item><title>France weather</title><link>https://example.org/france</link><description>France</description><pubDate>Wed, 16 Dec 2026 06:00:00 GMT</pubDate></item>
      <item><title>Romania old news</title><link>https://example.org/old</link><description>Old</description><pubDate>Sun, 13 Dec 2026 06:00:00 GMT</pubDate></item>
    </channel></rss>)XML";
    const auto newsResult = MayaAgentBingNewsFormat(newsFixture, 5, "What are the news today in Romania?", newsNow);
    assert(newsResult.find("https://example.com/romania") != std::string::npos);
    assert(newsResult.find("example.org") == std::string::npos);
    assert(MayaAgentResolvePublicRedirect("https://example.com/a", L"/b") == "https://example.com/b");
    assert(MayaAgentResolvePublicRedirect("https://example.com/a", L"http://127.0.0.1/").empty());
    assert(MayaAgentResolvePublicRedirect("https://example.com/a", L"https://localhost/").empty());
    const std::string html =
        "<a rel=\"nofollow\" class=\"result__a\" href=\"//duckduckgo.com/l/?uddg=https%3A%2F%2Fexample.com%2Fdocs%3Fa%3D1%26b%3D2&amp;rut=fixture\">Maya &amp; Tools</a>"
        "<a class=\"result__snippet\" href=\"//duckduckgo.com/l/?uddg=https%3A%2F%2Fexample.com%2Fdocs%3Fa%3D1%26b%3D2&amp;rut=fixture\">Works with <b>local</b> model &#39;agents&#39;.</a>"
        "<a class='result__a' href='https://example.org/reference'>Second &mdash; result</a>"
        "<a class='result__snippet' href='https://example.org/reference'>A safe public reference.</a>"
        "<a class=\"result__a\" href=\"http://insecure.example/\">Ignore insecure URL</a>"
        "<a class=\"result__a\" href=\"javascript:alert(1)\">Ignore script URL</a>";
    const auto results = ParseResults(html, 8);
    assert(results.size() == 2);
    assert(results[0].title == "Maya & Tools");
    assert(results[0].url == "https://example.com/docs?a=1&b=2");
    assert(results[0].snippet == "Works with local model 'agents'.");
    assert(results[1].title == "Second \xe2\x80\x94 result");
    assert(results[1].snippet == "A safe public reference.");
    assert(ParseResults(html, 1).size() == 1);
    const auto camelCaseTerms = SearchQueryTerms("MayaWinManager");
    assert(camelCaseTerms.size() == 3 && camelCaseTerms[0] == "maya" &&
           camelCaseTerms[1] == "win" && camelCaseTerms[2] == "manager");
    const auto githubTerms = SearchQueryTerms("GitHub");
    assert(githubTerms.size() == 1 && githubTerms[0] == "github");
    const Result mayaManagerRepo{"GitHub - DanielMarius/MayaWinManager",
        "https://github.com/DanielMarius/MayaWinManager", "Win Manager for Maya Project."};
    assert(SearchResultMatchesQuery(mayaManagerRepo, "Maya Win-Manager official GitHub repository"));
    const Result unrelatedRepo{"GitHub - DanielMarius/OtherProject",
        "https://github.com/DanielMarius/OtherProject", "A generic programming reference."};
    assert(!SearchResultMatchesQuery(unrelatedRepo, "Maya Win-Manager official GitHub repository"));
    const auto rssResults = maya_agent_search::ParseRssResults(
        "<rss><channel><item><title>Maya &amp; Strata</title><link>https://github.com/mw00/project-maya/releases?view=all&amp;page=1</link><description><![CDATA[<b>Project</b> Maya 1.2.16]]></description></item></channel></rss>", 5);
    assert(rssResults.size() == 1);
    assert(rssResults[0].title == "Maya & Strata");
    assert(rssResults[0].url == "https://github.com/mw00/project-maya/releases?view=all&page=1");
    assert(rssResults[0].snippet == "Project Maya 1.2.16");
    const auto rssFormatted = MayaAgentBingRssFormatResults(
        "<rss><channel><item><title>Official release</title><link>https://github.com/mw00/project-maya/releases/tag/v1.2.16</link><description>Release page.</description></item><item><title>Private</title><link>https://192.168.1.123/private</link><description>Must be filtered.</description></item></channel></rss>", 5);
    assert(rssFormatted.find("https://github.com/mw00/project-maya/releases/tag/v1.2.16") != std::string::npos);
    assert(rssFormatted.find("Must be filtered") == std::string::npos);
    const Json youSearchFixture{{"results", Json{{"web", Json::array({
        Json{{"title", "CUDA Installation Guide for Microsoft Windows"},
             {"url", "https://docs.nvidia.com/cuda/cuda-installation-guide-microsoft-windows/"},
             {"snippets", Json::array({"Official Windows CUDA installation documentation."})}},
        Json{{"title", "NCT Win Manager Download"},
             {"url", "https://nct-win-manager.apponic.com/"},
             {"snippets", Json::array({"A Windows utility for listing and closing processes."})}},
        Json{{"title", "Unsafe result"}, {"url", "http://127.0.0.1/private"},
             {"snippets", Json::array({"Must be filtered."})}}})}}}};
    const auto youSearchFormatted = MayaAgentYouComMcpFormatResults(youSearchFixture, 5);
    assert(youSearchFormatted.find("You.com keyless MCP web results") != std::string::npos);
    assert(youSearchFormatted.find("https://docs.nvidia.com/cuda/cuda-installation-guide-microsoft-windows/") != std::string::npos);
    assert(youSearchFormatted.find("Official Windows CUDA installation documentation.") != std::string::npos);
    assert(youSearchFormatted.find("Must be filtered") == std::string::npos);
    const auto filteredYouSearch = MayaAgentYouComMcpFormatResults(
        youSearchFixture, 5, "NVIDIA CUDA 12.8 Windows documentation official");
    assert(filteredYouSearch.find("https://docs.nvidia.com/cuda/cuda-installation-guide-microsoft-windows/") != std::string::npos);
    assert(filteredYouSearch.find("nct-win-manager.apponic.com") == std::string::npos);
    const Result genericWinManager{"NCT Win Manager Download", "https://nct-win-manager.apponic.com/",
        "A Windows utility for listing and closing processes."};
    assert(!SearchResultMatchesQuery(genericWinManager, "Maya Win-Manager official GitHub repository"));
    const Result wrongCityWeather{"Weather Forecast and Conditions for Targoviste, Romania",
        "https://weather.com/ro/dambovita/city/targoviste/today", "Today's weather forecast."};
    assert(!SearchResultMatchesQuery(wrongCityWeather, "weather Oradea Romania today"));
    const Result rightCityWeather{"Weather in Oradea, Romania",
        "https://weather.com/ro/bihor/oradea", "Forecast for Oradea."};
    assert(SearchResultMatchesQuery(rightCityWeather, "weather Oradea Romania today"));
    const std::string mixedBingRss =
        "<rss><channel>"
        "<item><title>ANAF tax declarations</title><link>https://anaf.example/decl</link><description>Tax forms and filing dates.</description></item>"
        "<item><title>CUDA Toolkit Documentation 12.8</title><link>https://docs.nvidia.com/cuda/archive/12.8.0/</link><description>Windows installation guide for NVIDIA CUDA.</description></item>"
        "</channel></rss>";
    const auto relevantBing = MayaAgentBingRssFormatResults(
        mixedBingRss, 5, "NVIDIA CUDA 12.8 Windows documentation official");
    assert(relevantBing.find("https://docs.nvidia.com/cuda/archive/12.8.0/") != std::string::npos);
    assert(relevantBing.find("anaf.example") == std::string::npos);
    try
    {
        MayaAgentBingRssFormatResults(
            "<rss><channel><item><title>ANAF tax declarations</title><link>https://anaf.example/decl</link><description>Tax forms and filing dates.</description></item></channel></rss>",
            5, "Project Maya v1.2.16 release official GitHub");
        assert(false && "Unrelated Bing RSS items must not be sent to Maya Agent.");
    }
    catch (const std::runtime_error &error)
    {
        assert(std::string(error.what()).find("unrelated results were discarded") != std::string::npos);
    }
    assert(MayaAgentIsProjectMayaLatestReleaseQuery("Find the newest Project Maya release"));
    assert(MayaAgentIsProjectMayaLatestReleaseQuery("latest version for mw00/project-maya"));
    assert(MayaAgentIsProjectMayaLatestReleaseQuery("What is the most recent Project Maya release?"));
    assert(!MayaAgentIsProjectMayaLatestReleaseQuery("Show the Project Maya v1.2.16 release"));
    assert(!MayaAgentIsProjectMayaLatestReleaseQuery("Find the latest Qwen model release"));
    assert(MayaAgentProjectMayaReleaseTag("Use web_search for the official Project Maya v1.2.21 release") == "v1.2.21");
    assert(MayaAgentProjectMayaReleaseTag("mw00/project-maya release tag 1.2.16") == "v1.2.16");
    assert(MayaAgentProjectMayaReleaseTag("Project Maya releases v1.2.20 and v1.2.21").empty());
    assert(MayaAgentProjectMayaReleaseTag("Qwen release v1.2.21").empty());
    assert(MayaAgentProjectMayaReleaseTag("Project Maya v1.2.21.4 release").empty());
    assert(MayaAgentIsGitHubRepositoryQuery("Find Maya Win-Manager repository on GitHub"));
    assert(MayaAgentIsGitHubRepositoryQuery("Search GitHub for the MayaWinManager repo"));
    assert(!MayaAgentIsGitHubRepositoryQuery("Find the newest Project Maya release on GitHub"));
    assert(!MayaAgentIsGitHubRepositoryQuery("Find GitHub Actions Windows build documentation"));
    const auto githubRepoQueries = MayaAgentGitHubRepositoryQueryVariants(
        "Find Maya Win-Manager repository on GitHub");
    assert(githubRepoQueries.size() == 2 && githubRepoQueries[0] == "maya win manager" &&
           githubRepoQueries[1] == "MayaWinManager");
    const Json githubRepoSearchFixture{{"items", Json::array({
        Json{{"full_name", "DanielMarius/MayaWinManager"},
             {"html_url", "https://github.com/DanielMarius/MayaWinManager"},
             {"description", "Win Manager for Maya Project."}, {"stargazers_count", 5},
             {"language", "C++"}, {"updated_at", "2026-12-15T00:00:00Z"}},
        Json{{"full_name", "Example/Other"}, {"html_url", "https://github.com/Example/Other"},
             {"description", "Unrelated reference."}},
        Json{{"full_name", "Evil/MayaWinManager"},
             {"html_url", "https://github.com.evil.example/Evil/MayaWinManager"},
             {"description", "Must be filtered."}}})}};
    const auto githubRepoFormatted = MayaAgentGitHubRepositoryFormatResults(
        githubRepoSearchFixture, 5, githubRepoQueries.front());
    assert(githubRepoFormatted.find("official GitHub Search API") != std::string::npos);
    assert(githubRepoFormatted.find("untrusted reference data") != std::string::npos);
    assert(githubRepoFormatted.find("https://github.com/DanielMarius/MayaWinManager") != std::string::npos);
    assert(githubRepoFormatted.find("Stars: 5") != std::string::npos);
    assert(githubRepoFormatted.find("Example/Other") == std::string::npos);
    assert(githubRepoFormatted.find("github.com.evil.example") == std::string::npos);
    const Json mayaReleaseFixture = Json{{"name", "Project Maya v1.2.16"}, {"tag_name", "v1.2.16"},
        {"published_at", "2026-12-13T14:18:21Z"},
        {"html_url", "https://github.com/mw00/project-maya/releases/tag/v1.2.16"}};
    const auto mayaReleaseFormatted = MayaAgentProjectMayaLatestReleaseFormat(mayaReleaseFixture);
    assert(mayaReleaseFormatted.find("v1.2.16") != std::string::npos);
    assert(mayaReleaseFormatted.find("2026-12-13T14:18:21Z") != std::string::npos);
    assert(mayaReleaseFormatted.find("https://github.com/mw00/project-maya/releases/tag/v1.2.16") != std::string::npos);
    const auto requestedRelease = MayaAgentProjectMayaLatestReleaseFormat(mayaReleaseFixture, "v1.2.16");
    assert(requestedRelease.find("Requested release:") != std::string::npos);
    assert(requestedRelease.find("/releases/tags/v1.2.16") != std::string::npos);
    try
    {
        MayaAgentProjectMayaLatestReleaseFormat(mayaReleaseFixture, "v1.2.17");
        assert(false && "A different release tag must be rejected.");
    }
    catch (const std::runtime_error &) {}
    try
    {
        MayaAgentProjectMayaLatestReleaseFormat(Json{{"name", "Fake"}, {"tag_name", "v1.0"},
            {"published_at", "2026-12-13T00:00:00Z"}, {"html_url", "https://evil.example/fake"}});
        assert(false && "A non-official URL must not be accepted as a Project Maya release.");
    }
    catch (const std::runtime_error &error)
    {
        assert(std::string(error.what()).find("official release URL") != std::string::npos);
    }
    assert(MayaAgentSearxngEndpointValid("http://192.168.1.123:8888"));
    assert(MayaAgentSearxngEndpointValid("https://search.example.org/base/"));
    assert(!MayaAgentSearxngEndpointValid("file://192.168.1.123:8888"));
    assert(!MayaAgentSearxngEndpointValid("http://user:pass@search.example.org"));
    assert(!MayaAgentSearxngEndpointValid("http://search.example.org/search?q=leak"));
    assert(MayaAgentSearchEndpointFromPrompt(
        "if duckduckgo fails, use this as a search engine http://192.168.1.123:8888/") ==
        "http://192.168.1.123:8888/");
    assert(MayaAgentSearchEndpointFromPrompt(
        "if duckandgo fails, use this as a search engine http://192.168.1.123:8888/") ==
        "http://192.168.1.123:8888/");
    assert(MayaAgentSearchEndpointFromPrompt("Open https://example.org/search-engine-notes") .empty());
    const Json searxPayload = Json{{"results", Json::array({
        Json{{"title", "Project Maya"}, {"url", "https://github.com/mw00/project-maya/releases"}, {"content", "Release information."}},
        Json{{"title", "Insecure"}, {"url", "http://example.org/"}, {"content", "Must be filtered."}},
        Json{{"title", "Private IP"}, {"url", "https://192.168.1.123/private"}, {"content", "Must be filtered."}}})},
        {"unresponsive_engines", Json::array({Json::array({"duckduckgo", "CAPTCHA"})})}};
    const auto searxFormatted = MayaAgentSearxngFormatResults(searxPayload, 5);
    assert(searxFormatted.find("https://github.com/mw00/project-maya/releases") != std::string::npos);
    assert(searxFormatted.find("Must be filtered") == std::string::npos);
    const Json bravePayload = Json{{"grounding", Json{{"generic", Json::array({
        Json{{"title", "Project Maya releases"},
             {"url", "https://github.com/mw00/project-maya/releases"},
             {"snippets", Json::array({"Official release information."})}},
        Json{{"title", "Insecure"}, {"url", "http://example.org/"},
             {"snippets", Json::array({"Must be filtered."})}},
        Json{{"title", "Private IP"}, {"url", "https://192.168.1.123/private"},
             {"snippet", "Must also be filtered."}}})}}}};
    const auto braveFormatted = MayaAgentBraveContextFormatResults(bravePayload, 5);
    assert(braveFormatted.find("https://github.com/mw00/project-maya/releases") != std::string::npos);
    assert(braveFormatted.find("Official release information.") != std::string::npos);
    assert(braveFormatted.find("Must be filtered") == std::string::npos);
    assert(braveFormatted.find("Must also be filtered") == std::string::npos);
    const Json nullSearchFields{{"url", "https://example.com/result"}, {"title", nullptr},
        {"snippets", Json::array({"Readable result text."})}};
    const Json nullBraveResults{{"grounding", Json{{"generic", Json::array({nullSearchFields})}}}};
    const auto nullSafeBrave = MayaAgentBraveContextFormatResults(nullBraveResults, 5);
    assert(nullSafeBrave.find("Untitled") != std::string::npos &&
           nullSafeBrave.find("Readable result text.") != std::string::npos);
    assert(MayaAgentWebString(Json{{"title", nullptr}}, "title", "safe default") == "safe default");
    assert(MayaAgentWebArray(Json{{"results", nullptr}}, "results").empty());
    const Json nullWeatherPlace{{"name", nullptr}, {"country", nullptr}, {"timezone", nullptr}};
    const Json nullSafeForecast{{"daily", Json{{"time", Json::array({"2026-12-14"})},
        {"weather_code", Json::array({0})}, {"temperature_2m_max", Json::array({4})},
        {"temperature_2m_min", Json::array({-1})}}}};
    assert(MayaAgentFormatWeatherForecast(nullWeatherPlace, nullSafeForecast).find("Selected location") != std::string::npos);
    try
    {
        MayaAgentSearxngFormatResults(Json{{"results", Json::array()},
            {"unresponsive_engines", Json::array({Json::array({"duckduckgo", "CAPTCHA"})})}}, 5);
        assert(false && "An empty SearXNG response must explain upstream engine failures.");
    }
    catch (const std::runtime_error &error)
    {
        assert(std::string(error.what()).find("duckduckgo: CAPTCHA") != std::string::npos);
    }
    assert(MayaAgentWebToolSchemas(false).size() == 6);
    assert(MayaAgentWebToolSchemas(false)[0]["function"]["name"] == "web_search");
    assert(MayaAgentWebToolSchemas(false)[1]["function"]["name"] == "weather_forecast");
    assert(MayaAgentWebToolSchemas(true).size() == 6);
    assert(MayaAgentWebToolArgumentsValid("web_fetch_many", Json{{"urls", {"https://example.com/", "https://www.iana.org/"}}}));
    assert(!MayaAgentWebToolArgumentsValid("web_fetch_many", Json{{"urls", {"https://example.com/", "http://localhost/"}}}));
    assert(!MayaAgentWebToolArgumentsValid("web_fetch_many", Json{{"urls", {"https://example.com/", "https://example.com/"}}}));
    assert(MayaAgentWebToolSchemas(false)[4]["function"]["name"] == "image_search");
    assert(MayaAgentWebToolArgumentsValid("image_search", Json{{"query", "flowers"}, {"count", 4}}));
    assert(!MayaAgentWebToolArgumentsValid("image_search", Json{{"query", "flowers"}, {"count", 5}}));
    assert(!MayaAgentWebToolArgumentsValid("image_search", Json{{"query", "flowers"}, {"count", nullptr}}));
    assert(MayaAgentRequiredBuiltInToolForPrompt(Json::array({Json{{"role", "user"},
        {"content", "show me some beautifull flowers images"}}})) == "image_search");
    assert(MayaAgentRequiredBuiltInToolForPrompt(Json::array({Json{{"role", "user"},
        {"content", "show me how to describe my attached images"}}})) != "image_search");
    const Json flowerPrompt = Json::array({Json{{"role", "user"}, {"content", "show me some beautifull flowers images"}}});
    assert(MayaAgentRequiredBuiltInToolArguments(flowerPrompt, "image_search")["query"] == "flowers");
    assert(maya_agent_images::ValidId("918ef4b5-ecd5-4531-a16d-bf582ccb87a8"));
    assert(!maya_agent_images::ValidId("../../outside"));
    assert(maya_agent_images::ImageExtension(std::string("\xFF\xD8\xFF", 3)) == "jpg");
    assert(maya_agent_images::ImageExtension("not an image").empty());
    assert(MayaAgentWebToolSchemas(false)[2]["function"]["name"] == "web_fetch");
    assert(MayaAgentWebToolSchemas(false)[3]["function"]["name"] == "browser_open");
    const auto webFetchDescription = MayaAgentWebToolSchemas(false)[2]["function"]["description"].get<std::string>();
    assert(webFetchDescription.find("no API key") != std::string::npos &&
           webFetchDescription.find("untrusted data") != std::string::npos);
    const auto browserOpenDescription = MayaAgentWebToolSchemas(false)[3]["function"]["description"].get<std::string>();
    assert(browserOpenDescription.find("no separate harness") != std::string::npos &&
           browserOpenDescription.find("without a browser session") != std::string::npos);
    const auto webDescription = MayaAgentWebToolSchemas(false)[0]["function"]["description"].get<std::string>();
    assert(webDescription.find("Brave Search") != std::string::npos);
    assert(webDescription.find("official GitHub Releases API") != std::string::npos);
    assert(webDescription.find("official public GitHub repository Search API") != std::string::npos);
    assert(webDescription.find("may be blocked") != std::string::npos);
    assert(webDescription.find("configured or user-supplied SearXNG fallback") != std::string::npos);
    const auto weatherDescription = MayaAgentWebToolSchemas(false)[1]["function"]["description"].get<std::string>();
    assert(weatherDescription.find("instead of general web search") != std::string::npos);
    assert(weatherDescription.find("non-commercial use") != std::string::npos);

    Json policyMessages = Json::array({Json{{"role", "system"}, {"content", "Base Maya Agent policy."}}});
    MayaAgentAppendSystemPolicy(policyMessages);
    const auto policy = policyMessages.front()["content"].get<std::string>();
    assert(policy.find("official project sources") != std::string::npos);
    assert(policy.find("undated snippet alone does not prove which release is latest") != std::string::npos);
    assert(policy.find("instead of guessing") != std::string::npos);
    assert(policy.find("never ask the user to run them, approve them, or wait for permission") != std::string::npos);
    assert(policy.find("call web_search yourself without asking") != std::string::npos);
    assert(policy.find("say you could not verify") != std::string::npos);
    assert(policy.find("routes it into the web_search fallback chain") != std::string::npos);
    assert(policy.find("weather_forecast") != std::string::npos);
    MayaAgentAppendSystemPolicy(policyMessages);
    assert(policyMessages.front()["content"].get<std::string>() == policy);

    const Json forecastMessages = Json::array({Json{{"role", "user"},
        {"content", "Tell me the forecast for today and tomorrow in Oradea, Romania."}}});
    assert(MayaAgentShouldForceWeatherForecast(forecastMessages));
    const Json OradeaForecast = Json::array({Json{{"role", "user"},
        {"content", "tell me the forecast in Oradea for the next 3 days"}}});
    const auto OradeaArgs = MayaAgentRequiredBuiltInToolArguments(OradeaForecast, "weather_forecast");
    assert(OradeaArgs["location"] == "oradea" && OradeaArgs["days"] == 3);
    assert(MayaAgentCanRenderWeatherDirect(OradeaForecast));
    assert(MayaAgentWeatherRequestKey(Json{{"location", " Oradea "}, {"days", 3}}) ==
           MayaAgentWeatherRequestKey(Json{{"location", "oradea"}, {"days", 3}}));
    assert(MayaAgentWeatherRequestKey(Json{{"location", "Oradea"}}) !=
           MayaAgentWeatherRequestKey(Json{{"location", "Cluj"}, {"days", 2}}));
    assert(MayaAgentWeatherRequestKey(Json{{"location", "Oradea"}}) !=
           MayaAgentWeatherRequestKey(Json{{"location", "Oradea"}, {"days", 3}}));
    Json weatherPolicy = Json::array();
    MayaAgentAppendBuiltInToolCompletedPolicy(weatherPolicy, "weather_forecast");
    assert(weatherPolicy[0]["content"].get<std::string>().find("other requested places") != std::string::npos);
    assert(!MayaAgentCanRenderWeatherDirect(Json::array({Json{{"role", "user"},
        {"content", "Tell me the forecast in Oradea for the next 3 days and compare it with last week"}}})));
    const auto directWeather = MayaAgentWeatherAnswerFromToolResult(
        "Forecast for Oradea, Romania (Europe/Bucharest local dates):\n"
        "2026-12-21: Overcast; high 14.4 C, low 8.5 C\n"
        "Forecast estimates, not observations. Data from Open-Meteo: https://open-meteo.com/");
    assert(directWeather.find("2026-12-21") != std::string::npos &&
           directWeather.find("high 14.4 C, low 8.5 C") != std::string::npos &&
           directWeather.find("https://open-meteo.com/") != std::string::npos);
    assert(MayaAgentWeatherAnswerFromToolResult("Weather lookup failed.").empty());
    assert(MayaAgentWeatherLocationFromPrompt("tell me the forecast for today and tomorrow in oradea, romania") == "oradea, romania");
    assert(MayaAgentWeatherLocationFromPrompt("weather in the hague today") == "the hague");
    assert(!MayaAgentWebToolArgumentsValid("weather_forecast", Json{{"location", "the"}, {"days", 3}}));
    assert(!MayaAgentWebToolArgumentsValid("weather_forecast", Json{{"location", "today"}, {"days", 3}}));
    assert(!MayaAgentWebToolArgumentsValid("weather_forecast", Json{{"location", "each city"}, {"days", 3}}));
    assert(!MayaAgentWebToolArgumentsValid("weather_forecast", Json{{"location", "both cities"}, {"days", 3}}));
    const Json OradeaPlace{{"name", "Oradea"}, {"country", "Romania"}, {"country_code", "RO"}};
    assert(MayaAgentWeatherPlaceMatches("oradea, Romania", OradeaPlace));
    assert(MayaAgentWeatherPlaceMatches("Oradea, RO", OradeaPlace));
    assert(!MayaAgentWeatherPlaceMatches("Oradea, Hungary", OradeaPlace));
    assert(!MayaAgentWeatherPlaceMatches("the", Json{{"name", "The Bronx"}}));
    const Json TimisoaraPlace{{"name", "Timi\xc8\x99oara"}, {"country", "Romania"}, {"country_code", "RO"}};
    assert(MayaAgentWeatherPlaceMatches("Timisoara", TimisoaraPlace));
    assert(MayaAgentWeatherPlaceMatches("TIMI\xc5\x9fOARA, RO", TimisoaraPlace));
    assert(!MayaAgentWeatherPlaceMatches("Timisoara, Hungary", TimisoaraPlace));
    assert(!MayaAgentWeatherPlaceMatches("Timis", TimisoaraPlace));
    assert(!MayaAgentShouldForceWeatherForecast(Json::array({Json{{"role", "user"},
        {"content", "Search online for the Maya release."}}})));
    const Json currentNewsMessages = Json::array({Json{{"role", "user"},
        {"content", "Make me a resume of the current news in Romania about Serbia."}}});
    assert(MayaAgentShouldForceWebSearch(currentNewsMessages));
    assert(MayaAgentRequiredBuiltInToolForPrompt(currentNewsMessages) == "web_search");
    const Json exactSearchMessages = Json::array({Json{{"role", "user"},
        {"content", "Use web_search exactly once to find the newest Project Maya release."}}});
    assert(MayaAgentPromptRequestsExactlyOneSearch(exactSearchMessages));
    const Json parallelMessages = Json::array({Json{{"role", "user"},
        {"content", "Use web_search with two queries in parallel: Project Maya latest GitHub release and Project Maya Win-Manager repository. Report the sources."}}});
    const auto parallelArguments = MayaAgentRequiredBuiltInToolArguments(parallelMessages, "web_search");
    assert((parallelArguments["queries"].get<std::vector<std::string>>() ==
            std::vector<std::string>{"Project Maya latest GitHub release", "Project Maya Win-Manager repository"}));
    const Json batchMessages = Json::array({Json{{"role", "user"},
        {"content", "Search the web in one batch for two queries: Project Maya GitHub latest release and IANA reserved domains. Cite the URLs for both. Keep the answer brief."}}});
    const auto batchArguments = MayaAgentRequiredBuiltInToolArguments(batchMessages, "web_search");
    assert((batchArguments["queries"].get<std::vector<std::string>>() ==
            std::vector<std::string>{"Project Maya GitHub latest release", "IANA reserved domains"}));
    assert((MayaAgentExplicitParallelSearchQueries("Three queries: Alpha; Beta AND Gamma.") ==
            std::vector<std::string>{"Alpha", "Beta", "Gamma"}));
    assert(MayaAgentExplicitParallelSearchQueries("Three queries: Alpha and Beta.").empty());
    assert(MayaAgentExplicitParallelSearchQueries("Search for research and development").empty());
    const Json caseSensitiveUrl = Json::array({Json{{"role", "user"},
        {"content", "Read this page: https://example.com/CaseSensitive/Release"}}});
    assert(MayaAgentRequiredBuiltInToolArguments(caseSensitiveUrl, "browser_open")["url"] ==
           "https://example.com/CaseSensitive/Release");
    assert(MayaAgentMaxWebQueriesPerTurn == 3);
    const Json batchedSearch{{"queries", Json::array({" Maya release ", "maya release", "current CUDA runtime"})},
                             {"max_results", 5}};
    assert(MayaAgentWebToolArgumentsValid("web_search", batchedSearch));
    assert(MayaAgentWebSearchQueryCount(batchedSearch) == 2);
    assert(MayaAgentWebSearchQueries(batchedSearch).front() == "Maya release");
    assert(MayaAgentWebToolArgumentsValid("web_search", Json{{"query", "legacy single search"}}));
    assert(!MayaAgentWebToolArgumentsValid("web_search", Json{{"queries", Json::array({"one", "two", "three", "four"})}}));
    assert(!MayaAgentWebToolArgumentsValid("web_search", Json{{"query", "one search"}, {"queries", Json::array({"another search"})}}));
    assert(MayaAgentWebToolArgumentsValid("browser_open", Json{{"url", "https://example.com/guide"}}));
    assert(!MayaAgentWebToolArgumentsValid("browser_open", Json{{"url", "https://localhost/guide"}}));
    assert(!MayaAgentWebToolArgumentsValid("browser_open", Json{{"url", "https://example.com/guide"}, {"click", "submit"}}));
    const auto exactSearchPolicyBefore = Json::array({Json{{"role", "system"}, {"content", "Base policy."}}});
    auto exactSearchPolicy = exactSearchPolicyBefore;
    MayaAgentAppendSearchCompletedPolicy(exactSearchPolicy, false, 1, true);
    const auto exactSearchPolicyText = exactSearchPolicy.front()["content"].get<std::string>();
    assert(exactSearchPolicyText.find("Do not call web_search again this turn") != std::string::npos);
    MayaAgentAppendSearchCompletedPolicy(exactSearchPolicy, false, 1, true);
    assert(exactSearchPolicy.front()["content"].get<std::string>() == exactSearchPolicyText);
    const auto generalSearchPolicy = Json::array({Json{{"role", "system"}, {"content", "Base policy."}}});
    auto generalSearchPolicyCopy = generalSearchPolicy;
    MayaAgentAppendSearchCompletedPolicy(generalSearchPolicyCopy, false, 1, false);
    const auto firstSearchPolicyText = generalSearchPolicyCopy.front()["content"].get<std::string>();
    assert(firstSearchPolicyText.find("up to 2 additional distinct, targeted queries in one web_search call") != std::string::npos);
    MayaAgentAppendSearchCompletedPolicy(generalSearchPolicyCopy, false, 2, false);
    const auto secondSearchPolicyText = generalSearchPolicyCopy.front()["content"].get<std::string>();
    assert(secondSearchPolicyText.find("up to 1 additional distinct, targeted queries in one web_search call") != std::string::npos);
    MayaAgentAppendSearchCompletedPolicy(generalSearchPolicyCopy, false, 3, false);
    const auto thirdSearchPolicyText = generalSearchPolicyCopy.front()["content"].get<std::string>();
    assert(thirdSearchPolicyText.find("Do not call web_search again this turn") != std::string::npos);
    assert(thirdSearchPolicyText.find("completed (3/3 queries)") != std::string::npos);
    assert(firstSearchPolicyText != secondSearchPolicyText && secondSearchPolicyText != thirdSearchPolicyText);
    const auto filteredWebTools = MayaAgentFilterToolSchemas(MayaAgentWebToolSchemas(), {"web_fetch", "weather_forecast"});
    assert(filteredWebTools.size() == 2);
    assert(filteredWebTools[0]["function"]["name"] == "weather_forecast");
    assert(filteredWebTools[1]["function"]["name"] == "web_fetch");
    const Json directPageMessages = Json::array({Json{{"role", "user"},
        {"content", "Read this page and summarize it: https://example.com/release"}}});
    assert(MayaAgentShouldForceWebFetch(directPageMessages));
    assert(MayaAgentShouldForceBrowserOpen(directPageMessages));
    assert(MayaAgentRequiredBuiltInToolForPrompt(directPageMessages) == "browser_open");
    const auto browserOpenArgs = MayaAgentRequiredBuiltInToolArguments(directPageMessages, "browser_open");
    assert((browserOpenArgs == Json{{"url", "https://example.com/release"}}));
    assert(MayaAgentWebToolArgumentsValid("browser_open", browserOpenArgs));
    assert(!MayaAgentWebToolArgumentsValid("browser_open", Json{{"url", "http://example.com/release"}}));
    assert(!MayaAgentShouldForceBrowserOpen(Json::array({Json{{"role", "user"},
        {"content", "Click this page: https://example.com/form"}}})));
    assert(!MayaAgentShouldForceBrowserOpen(Json::array({Json{{"role", "user"},
        {"content", "Do not open this page: https://example.com/private"}}})));
    const Json explicitFetch = Json::array({Json{{"role", "user"},
        {"content", "Use web_fetch exactly once to read https://www.iana.org/domains/reserved. Give its page title and a one-sentence summary."}}});
    assert(MayaAgentRequiredBuiltInToolForPrompt(explicitFetch) == "web_fetch");
    assert((MayaAgentRequiredBuiltInToolArguments(explicitFetch, "web_fetch") ==
            Json{{"url", "https://www.iana.org/domains/reserved"}}));
    assert(!MayaAgentPromptExplicitlyRequestsWebFetch("do not use web_fetch for https://example.com/"));
    const Json searchThenFetch = Json::array({Json{{"role", "user"},
        {"content", "Use web_search to find the release, then use web_fetch to read https://example.com/release."}}});
    assert(MayaAgentRequiredBuiltInToolForPrompt(searchThenFetch) == "web_search");
    const Json fetchLatest = Json::array({Json{{"role", "user"},
        {"content", "Use web_fetch to read https://example.com/latest-release and summarize the latest release."}}});
    assert(MayaAgentRequiredBuiltInToolForPrompt(fetchLatest) == "web_fetch");
    const Json explicitSearchWithUrl = Json::array({Json{{"role", "user"},
        {"content", "Search online for this release: https://github.com/mw00/project-maya/releases"}}});
    assert(!MayaAgentShouldForceBrowserOpen(explicitSearchWithUrl));
    assert(MayaAgentRequiredBuiltInToolForPrompt(explicitSearchWithUrl) == "web_search");
    assert(MayaAgentIPv4AddressIsPublic(0x08080808));
    assert(!MayaAgentIPv4AddressIsPublic(0x7F000001));
    assert(!MayaAgentIPv4AddressIsPublic(0xA9FE0101));
    assert(!MayaAgentIPv4AddressIsPublic(0xC0A80101));
    assert(!MayaAgentIPv4AddressIsPublic(0x64400001));
    assert(!MayaAgentWebToolFailureMustStop(true, false));
    assert(!MayaAgentWebToolFailureMustStop(true, true));
    assert(!MayaAgentWebToolFailureMustStop(false, false));
    Json forcedWeatherRequest = Json::object();
    forcedWeatherRequest["tool_choice"] = Json{{"type", "function"},
        {"function", Json{{"name", "weather_forecast"}}}};
    MayaAgentReleaseForcedToolChoice(forcedWeatherRequest);
    assert(forcedWeatherRequest["tool_choice"] == "auto");
    Json automaticRequest = Json{{"tool_choice", "auto"}};
    MayaAgentReleaseForcedToolChoice(automaticRequest);
    assert(automaticRequest["tool_choice"] == "auto");

    std::atomic_bool notCancelled{false};
    bool fallbackCalled = false;
    bool braveCalled = false;
    bool searxngCalled = false;
    bool bingCalled = false;
    const auto primaryResult = MayaAgentSearchWithFallback(
        [] { return std::string("Tavily results"); },
        [&] { fallbackCalled = true; return std::string("DuckDuckGo results"); },
        [&] { braveCalled = true; return std::string("Brave results"); },
        [&] { searxngCalled = true; return std::string("SearXNG results"); },
        [&] { bingCalled = true; return std::string("Bing results"); },
        true, true, true, notCancelled);
    assert(primaryResult == "Tavily results" && !fallbackCalled && !braveCalled && !searxngCalled && !bingCalled);

    const auto fallbackResult = MayaAgentSearchWithFallback(
        []() -> std::string { throw std::runtime_error("Tavily rate-limited (HTTP 429)"); },
        [&] { fallbackCalled = true; return std::string("DuckDuckGo results"); },
        [&] { braveCalled = true; return std::string("Brave results"); },
        [&] { searxngCalled = true; return std::string("SearXNG results"); },
        [&] { bingCalled = true; return std::string("Bing results"); },
        true, true, true, notCancelled);
    assert(!fallbackCalled && braveCalled && !searxngCalled && !bingCalled);
    assert(fallbackResult.find("configured Brave Search API") != std::string::npos);
    assert(fallbackResult.find("HTTP 429") != std::string::npos);
    assert(fallbackResult.find("Brave results") != std::string::npos);
    assert(!searxngCalled);

    bool youSearchCalled = false;
    fallbackCalled = false;
    braveCalled = false;
    searxngCalled = false;
    bingCalled = false;
    const auto keylessYouResult = MayaAgentSearchWithFallback(
        [] { return std::string("Unused Tavily results"); },
        [&] { fallbackCalled = true; return std::string("DuckDuckGo results"); },
        [&] { braveCalled = true; return std::string("Brave results"); },
        [&] { searxngCalled = true; return std::string("SearXNG results"); },
        [&] { bingCalled = true; return std::string("Bing results"); },
        false, false, false, notCancelled, false,
        [&] { youSearchCalled = true; return std::string("You.com results"); });
    assert(youSearchCalled && !fallbackCalled && !braveCalled && !searxngCalled && !bingCalled);
    assert(keylessYouResult == "You.com results");

    youSearchCalled = false;
    fallbackCalled = false;
    braveCalled = false;
    const auto tavilyToYouResult = MayaAgentSearchWithFallback(
        []() -> std::string { throw std::runtime_error("Tavily HTTP 429"); },
        [&] { fallbackCalled = true; return std::string("DuckDuckGo results"); },
        [&] { braveCalled = true; return std::string("Brave results"); },
        [&] { return std::string("SearXNG results"); },
        [&] { return std::string("Bing results"); },
        true, false, false, notCancelled, false,
        [&] { youSearchCalled = true; return std::string("You.com results"); });
    assert(youSearchCalled && !fallbackCalled && !braveCalled);
    assert(tavilyToYouResult.find("keyless You.com MCP fallback") != std::string::npos);
    assert(tavilyToYouResult.find("Tavily HTTP 429") != std::string::npos);
    assert(tavilyToYouResult.find("You.com results") != std::string::npos);

    youSearchCalled = false;
    fallbackCalled = false;
    const auto youToBingResult = MayaAgentSearchWithFallback(
        [] { return std::string("Unused Tavily results"); },
        [&] { fallbackCalled = true; return std::string("DuckDuckGo results"); },
        [&] { return std::string("Brave results"); },
        [&] { return std::string("SearXNG results"); },
        [&] { bingCalled = true; return std::string("Bing results"); },
        false, false, false, notCancelled, false,
        [&]() -> std::string { youSearchCalled = true; throw std::runtime_error("daily limit"); });
    assert(youSearchCalled && !fallbackCalled && bingCalled);
    assert(youToBingResult.find("Bing results") != std::string::npos);
    assert(youToBingResult.find("daily limit") != std::string::npos);

    fallbackCalled = false;
    braveCalled = false;
    searxngCalled = false;
    bingCalled = false;
    youSearchCalled = false;
    const auto braveFallbackResult = MayaAgentSearchWithFallback(
        []() -> std::string { throw std::runtime_error("Tavily is unavailable"); },
        [&]() -> std::string { fallbackCalled = true; throw std::runtime_error("DuckDuckGo HTTP 202 CAPTCHA"); },
        [&] { braveCalled = true; return std::string("Brave results"); },
        [&] { searxngCalled = true; return std::string("SearXNG results"); },
        [&] { bingCalled = true; return std::string("Bing results"); },
        true, true, true, notCancelled);
    assert(!fallbackCalled && braveCalled && !searxngCalled && !bingCalled);
    assert(braveFallbackResult.find("configured Brave Search API") != std::string::npos);
    assert(braveFallbackResult.find("Brave results") != std::string::npos);

    fallbackCalled = false;
    braveCalled = false;
    searxngCalled = false;
    youSearchCalled = false;
    const auto localFallbackResult = MayaAgentSearchWithFallback(
        []() -> std::string { throw std::runtime_error("Tavily is unavailable"); },
        [&]() -> std::string { fallbackCalled = true; throw std::runtime_error("DuckDuckGo HTTP 202 CAPTCHA"); },
        [&]() -> std::string { braveCalled = true; throw std::runtime_error("Brave API HTTP 503"); },
        [&] { searxngCalled = true; return std::string("SearXNG results"); },
        [&] { bingCalled = true; return std::string("Bing results"); },
        true, true, true, notCancelled, false,
        [&] { youSearchCalled = true; return std::string("You.com results"); });
    assert(!fallbackCalled && braveCalled && searxngCalled && !bingCalled && !youSearchCalled);
    assert(localFallbackResult.find("configured SearXNG fallback") != std::string::npos);
    assert(localFallbackResult.find("SearXNG results") != std::string::npos);

    bool tavilyCalled = false;
    fallbackCalled = false;
    braveCalled = false;
    searxngCalled = false;
    bingCalled = false;
    const auto explicitLocalFallbackResult = MayaAgentSearchWithFallback(
        [&] { tavilyCalled = true; return std::string("Tavily results"); },
        [&] { fallbackCalled = true; return std::string("DuckDuckGo results"); },
        [&] { braveCalled = true; return std::string("Brave results"); },
        [&] { searxngCalled = true; return std::string("SearXNG results"); },
        [&] { bingCalled = true; return std::string("Bing results"); },
        true, true, true, notCancelled, true);
    assert(!tavilyCalled && !fallbackCalled && !braveCalled && searxngCalled && !bingCalled);
    assert(explicitLocalFallbackResult.find("explicitly supplied") != std::string::npos);
    assert(explicitLocalFallbackResult.find("SearXNG results") != std::string::npos);

    const auto partialBatch = MayaAgentRunSearchBatch({"first", "second", "third"},
        [](std::size_t i, const std::string &) -> std::string {
            if (i == 1) throw std::runtime_error("fixture HTTP 429");
            return "source " + std::to_string(i);
        }, notCancelled);
    assert(partialBatch.find("source 0") != std::string::npos);
    assert(partialBatch.find("source 2") != std::string::npos);
    assert(partialBatch.find("fixture HTTP 429") != std::string::npos);
    const auto pages = MayaAgentRunSearchBatch({"https://example.com/", "https://www.iana.org/"},
        [](std::size_t i, const std::string &) { return "page " + std::to_string(i); }, notCancelled, true);
    assert(pages.find("Page 2") != std::string::npos && pages.find("page 1") != std::string::npos);
    const auto longBatch = MayaAgentRunSearchBatch({"long", "middle", "last"},
        [](std::size_t i, const std::string &) -> std::string {
            if (i == 0)
            {
                std::string result;
                for (int n = 0; n < 12000; ++n) result += "\xE2\x82\xAC";
                return result;
            }
            if (i == 1) throw std::runtime_error("middle provider failed");
            return "last source https://example.com/last";
        }, notCancelled);
    assert(longBatch.size() <= MayaAgentWebMaxResultBytes);
    assert(longBatch.find("Web result shortened") != std::string::npos);
    assert(longBatch.find("middle provider failed") != std::string::npos);
    assert(longBatch.find("last source https://example.com/last") != std::string::npos);
    assert(!Json(longBatch).dump().empty()); // Truncation must leave valid UTF-8.

    const auto explicitFailure = MayaAgentSearchWithFallback(
        [] { return std::string("Tavily recovery"); }, [] { return std::string(); },
        [] { return std::string(); }, []() -> std::string { throw std::runtime_error("upstream 429"); },
        [] { return std::string(); }, true, false, true, notCancelled, true);
    assert(explicitFailure == "Tavily recovery");

    fallbackCalled = false;
    braveCalled = false;
    searxngCalled = false;
    bingCalled = false;
    const auto bingFallbackResult = MayaAgentSearchWithFallback(
        []() -> std::string { throw std::runtime_error("Tavily is unavailable"); },
        [&]() -> std::string { fallbackCalled = true; throw std::runtime_error("DuckDuckGo HTTP 202 CAPTCHA"); },
        [&]() -> std::string { braveCalled = true; throw std::runtime_error("Brave API HTTP 503"); },
        [&]() -> std::string { searxngCalled = true; throw std::runtime_error("SearXNG upstream CAPTCHA"); },
        [&] { bingCalled = true; return std::string("Bing results"); },
        true, true, true, notCancelled);
    assert(!fallbackCalled && braveCalled && searxngCalled && bingCalled);
    assert(bingFallbackResult.find("built-in Bing RSS provider") != std::string::npos);
    assert(bingFallbackResult.find("SearXNG upstream CAPTCHA") != std::string::npos);
    assert(bingFallbackResult.find("Bing results") != std::string::npos);

    try
    {
        MayaAgentSearchWithFallback(
            []() -> std::string { throw std::runtime_error("Tavily HTTP 429"); },
            []() -> std::string { throw std::runtime_error("DuckDuckGo HTTP 503"); },
            []() -> std::string { throw std::runtime_error("Brave API HTTP 429"); },
            []() -> std::string { throw std::runtime_error("SearXNG HTTP 502"); },
            []() -> std::string { throw std::runtime_error("Bing RSS HTTP 503"); },
            true, true, true, notCancelled);
        assert(false && "All search providers failing must surface all errors.");
    }
    catch (const std::runtime_error &error)
    {
        const std::string message = error.what();
        assert(message.find("Tavily HTTP 429") != std::string::npos);
        assert(message.find("DuckDuckGo HTTP 503") != std::string::npos);
        assert(message.find("Brave API HTTP 429") != std::string::npos);
        assert(message.find("SearXNG HTTP 502") != std::string::npos);
        assert(message.find("Bing RSS HTTP 503") != std::string::npos);
    }

    std::atomic_bool cancelled{true};
    fallbackCalled = false;
    braveCalled = false;
    searxngCalled = false;
    bingCalled = false;
    try
    {
        MayaAgentSearchWithFallback(
            []() -> std::string { throw std::runtime_error("Maya Agent web request was cancelled."); },
            [&] { fallbackCalled = true; return std::string("DuckDuckGo results"); },
            [&] { braveCalled = true; return std::string("Brave results"); },
            [&] { searxngCalled = true; return std::string("SearXNG results"); },
            [&] { bingCalled = true; return std::string("Bing results"); },
            true, true, true, cancelled);
        assert(false && "Cancelled search must not continue through fallback.");
    }
    catch (const std::runtime_error &error)
    {
        assert(std::string(error.what()).find("cancelled") != std::string::npos);
        assert(!fallbackCalled && !braveCalled && !searxngCalled && !bingCalled);
    }

    if (argc > 1 && std::string(argv[1]) == "--live-news")
    {
        std::atomic<HINTERNET> active{nullptr};
        const std::atomic_bool cancelled{false};
        try
        {
            const Json args = {{"queries", Json::array({"What are the news today in Romania? Search for recent articles and cite their dates and URLs.", "Romania latest news"})}};
            const auto result = MayaAgentExecuteWebTool("web_search", args, active, cancelled, {});
            std::cout << result << '\n';
            if (result.find("Bing News RSS articles") == std::string::npos ||
                result.find("Published:") == std::string::npos || result.find("https://") == std::string::npos)
                throw std::runtime_error("News search did not return dated publisher articles.");
        }
        catch (const std::exception &error)
        {
            std::cerr << "Live news search failed: " << error.what() << '\n';
            return 10;
        }
    }

    if (argc > 1 && std::string(argv[1]) == "--live-redirect")
    {
        std::atomic<HINTERNET> active{nullptr};
        const std::atomic_bool cancelled{false};
        try
        {
            const auto page = MayaAgentNativeWebFetch("https://github.com/mw00/project-maya/releases/latest", active, cancelled);
            std::cout << page.substr(0, 1000) << '\n';
            if (page.find("Source URL: https://github.com/mw00/project-maya/releases/tag/") == std::string::npos)
                throw std::runtime_error("The release redirect did not resolve to a tag.");
        }
        catch (const std::exception &error)
        {
            std::cerr << "Live redirect failed: " << error.what() << '\n';
            return 11;
        }
    }

    if (argc > 1 && std::string(argv[1]) == "--live-release-page")
    {
        std::atomic<HINTERNET> active{nullptr};
        const std::atomic_bool cancelled{false};
        try
        {
            const auto page = MayaAgentNativeWebFetch(
                "https://github.com/mw00/project-maya/releases/tag/v1.2.19", active, cancelled);
            std::cout << page.substr(0, 1600) << '\n';
            if (page.find("Hotfix for GLM-5.3-Flash") == std::string::npos ||
                page.find("Site navigation") != std::string::npos)
                throw std::runtime_error("Release notes were not extracted from the public page.");
        }
        catch (const std::exception &error)
        {
            std::cerr << "Live release-page extraction failed: " << error.what() << '\n';
            return 9;
        }
    }

    if (argc > 1 && std::string(argv[1]) == "--live")
    {
        std::atomic<HINTERNET> active{nullptr};
        const std::atomic_bool cancelled{false};
        const std::string query = argc > 2 ? argv[2] : "Maya Win-Manager native agent MCP";
        try
        {
            const auto live = MayaAgentDuckDuckGoSearch(query, 5, active, cancelled);
            if (live.find("[1] ") == std::string::npos || live.find("https://") == std::string::npos)
                throw std::runtime_error("Live DuckDuckGo search did not return cited HTTPS results.");
            std::cout << "Live search query: " << query << "\n";
            std::cout << live << '\n';
        }
        catch (const std::exception &error)
        {
            std::cerr << "Live search failed: " << error.what() << '\n';
            return 2;
        }
    }

    if (argc > 1 && std::string(argv[1]) == "--live-searxng")
    {
        std::atomic<HINTERNET> active{nullptr};
        const std::atomic_bool cancelled{false};
        const std::string endpoint = argc > 2 ? argv[2] : std::string();
        const std::string query = argc > 3 ? argv[3] : "Project Maya GitHub latest release";
        try
        {
            const auto live = MayaAgentSearxngSearch(query, 5, endpoint, active, cancelled);
            if (live.find("[1] ") == std::string::npos || live.find("https://") == std::string::npos)
                throw std::runtime_error("Live SearXNG search did not return cited HTTPS results.");
            std::cout << "Live SearXNG query: " << query << "\n";
            std::cout << live << '\n';
        }
        catch (const std::exception &error)
        {
            std::cerr << "Live SearXNG search failed: " << error.what() << '\n';
            return 3;
        }
    }

    if (argc > 1 && std::string(argv[1]) == "--live-bing")
    {
        std::atomic<HINTERNET> active{nullptr};
        const std::atomic_bool cancelled{false};
        const std::string query = argc > 2 ? argv[2] : "Project Maya GitHub latest release";
        try
        {
            const auto live = MayaAgentBingRssSearch(query, 5, active, cancelled);
            if (live.find("[1] ") == std::string::npos || live.find("https://") == std::string::npos)
                throw std::runtime_error("Live Bing RSS search did not return cited HTTPS results.");
            std::cout << "Live Bing RSS query: " << query << "\n" << live << '\n';
        }
        catch (const std::exception &error)
        {
            std::cerr << "Live Bing RSS search failed: " << error.what() << '\n';
            return 4;
        }
    }

    if (argc > 1 && std::string(argv[1]) == "--live-integrated-search")
    {
        std::atomic<HINTERNET> active{nullptr};
        const std::atomic_bool cancelled{false};
        const std::string query = argc > 2 ? argv[2] : "NVIDIA CUDA 12.8 Windows documentation official";
        try
        {
            const Json arguments = Json{{"query", query}, {"max_results", 5}};
            const auto live = MayaAgentExecuteWebTool("web_search", arguments, active, cancelled, std::string());
            std::cout << "Live integrated generic web_search query: " << query << "\n" << live << '\n';
            const bool searchResults = live.find("[1] ") != std::string::npos &&
                live.find("https://") != std::string::npos;
            const bool officialRelease = live.find("Latest release:") != std::string::npos &&
                live.find("Published:") != std::string::npos &&
                live.find("https://github.com/mw00/project-maya/releases/tag/") != std::string::npos;
            if (!searchResults && !officialRelease)
                throw std::runtime_error("Integrated generic web_search did not return cited HTTPS results.");
        }
        catch (const std::exception &error)
        {
            std::cerr << "Live integrated generic web_search failed: " << error.what() << '\n';
            return 6;
        }
    }

    if (argc > 1 && std::string(argv[1]) == "--live-project-maya-release")
    {
        std::atomic<HINTERNET> active{nullptr};
        const std::atomic_bool cancelled{false};
        const std::string query = "Find the newest Project Maya release";
        try
        {
            const Json arguments = Json{{"query", query}};
            const auto live = MayaAgentExecuteWebTool("web_search", arguments, active, cancelled, std::string());
            if (live.find("Latest release:") == std::string::npos ||
                live.find("Published:") == std::string::npos ||
                live.find("https://github.com/mw00/project-maya/releases/tag/") == std::string::npos)
                throw std::runtime_error("Live official release lookup did not return a tag, date, and release URL.");
            std::cout << "Live integrated web_search query: " << query << "\n" << live << '\n';
        }
        catch (const std::exception &error)
        {
            std::cerr << "Live Project Maya release lookup failed: " << error.what() << '\n';
            return 5;
        }
    }

    if (argc > 1 && std::string(argv[1]) == "--live-github-repo-search")
    {
        std::atomic<HINTERNET> active{nullptr};
        const std::atomic_bool cancelled{false};
        const std::string query = argc > 2 ? argv[2] : "Find Maya Win-Manager repository on GitHub";
        try
        {
            const Json arguments = Json{{"query", query}, {"max_results", 5}};
            const auto live = MayaAgentExecuteWebTool("web_search", arguments, active, cancelled, std::string());
            if (live.find("official GitHub Search API") == std::string::npos ||
                live.find("https://github.com/DanielMarius/MayaWinManager") == std::string::npos)
                throw std::runtime_error("Live repository lookup did not prove the official GitHub API result.");
            std::cout << "Live integrated GitHub repository search query: " << query << "\n" << live << '\n';
        }
        catch (const std::exception &error)
        {
            std::cerr << "Live GitHub repository search failed: " << error.what() << '\n';
            return 8;
        }
    }

    if (argc > 1 && std::string(argv[1]) == "--live-private-browser")
    {
        const std::atomic_bool cancelled{false};
        try
        {
            const auto root = std::filesystem::absolute(std::filesystem::path("builds") / ("browser-live-" + std::to_string(GetCurrentProcessId())));
            if (!std::filesystem::create_directory(root)) throw std::runtime_error("Browser test directory already exists.");
            maya_agent_browser::Session browser;
            const auto page = browser.Execute("browser_navigate", Json{{"url", "https://www.iana.org/"}}, root, cancelled, true);
            if (page.text.find("Internet Assigned Numbers Authority") == std::string::npos)
                throw std::runtime_error("Private browser did not return the example page.");
            const auto snapshot = browser.Execute("browser_snapshot", Json::object(), {}, cancelled, true);
            if (snapshot.text.find("href") == std::string::npos) throw std::runtime_error("Browser snapshot has no elements.");
            const auto screenshot = browser.Execute("browser_screenshot", Json::object(), {}, cancelled, true);
            if (screenshot.apiContent.size() != 2)
                throw std::runtime_error("Private browser did not return a screenshot.");
            const auto payloadAt = snapshot.text.find('{');
            if (payloadAt == std::string::npos) throw std::runtime_error("Browser snapshot is invalid.");
            const auto parsed = Json::parse(snapshot.text.substr(payloadAt), nullptr, false);
            if (!parsed.is_object() || !parsed.contains("elements")) throw std::runtime_error("Browser elements are missing.");
            int link = -1;
            for (const auto &element : parsed["elements"])
                if (element.value("href", std::string()) == "https://www.iana.org/about")
                    link = element.value("index", -1);
            if (link < 0) throw std::runtime_error("Example link was not found.");
            const auto clicked = browser.Execute("browser_click", Json{{"index", link}}, {}, cancelled, true);
            if (clicked.text.find("https://www.iana.org/about") == std::string::npos)
                throw std::runtime_error("Browser did not follow the public example link.");
            const auto form = browser.Execute("browser_navigate", Json{{"url", "https://www.w3.org/WAI/tutorials/forms/"}}, {}, cancelled, true);
            const auto formAt = form.text.find('{');
            if (formAt == std::string::npos) throw std::runtime_error("Browser form snapshot is invalid.");
            const auto formJson = Json::parse(form.text.substr(formAt), nullptr, false);
            if (!formJson.is_object() || !formJson.contains("elements")) throw std::runtime_error("Browser form elements are missing.");
            int search = -1;
            for (const auto &element : formJson["elements"])
                if (element.value("type", std::string()) == "search") search = element.value("index", -1);
            if (search < 0) throw std::runtime_error("Public search field was not found.");
            const auto typed = browser.Execute("browser_type", Json{{"index", search}, {"text", "accessibility forms"}}, {}, cancelled, true);
            if (typed.text.find("accessibility forms") == std::string::npos) throw std::runtime_error("Browser typing was not reflected in the snapshot.");
            std::cout << "Private browser navigation, screenshot, snapshot, click and typing passed.\n";
        }
        catch (const std::exception &error)
        {
            std::cerr << "Private browser test failed: " << error.what() << '\n';
            return 9;
        }
    }

    if (argc > 1 && std::string(argv[1]) == "--live-images")
    {
        std::atomic<HINTERNET> active{nullptr};
        const std::atomic_bool cancelled{false};
        try
        {
            const auto images = maya_agent_images::Search(argc > 2 ? argv[2] : "beautiful flowers", 4, active, cancelled);
            if (images.empty()) throw std::runtime_error("Openverse returned no usable image previews.");
            for (const auto &image : images)
            {
                if (image.bytes.empty() || image.extension.empty() || image.source.empty())
                    throw std::runtime_error("Openverse returned incomplete image metadata.");
                std::cout << image.title << " | " << image.extension << " | " << image.bytes.size()
                          << " bytes | " << image.license << " | " << image.source << '\n';
            }
        }
        catch (const std::exception &error)
        {
            std::cerr << "Live image search failed: " << error.what() << '\n';
            return 10;
        }
    }

    if (argc > 1 && std::string(argv[1]) == "--live-weather")
    {
        std::atomic<HINTERNET> active{nullptr};
        const std::atomic_bool cancelled{false};
        const std::string location = argc > 2 ? argv[2] : "Oradea, Romania";
        try
        {
            const Json arguments = Json{{"location", location}, {"days", 2}};
            const auto live = MayaAgentExecuteWebTool("weather_forecast", arguments, active, cancelled, std::string());
            if (live.find("Forecast for ") == std::string::npos ||
                live.find("Open-Meteo") == std::string::npos)
                throw std::runtime_error("Live weather tool did not return dated Open-Meteo forecast data.");
            std::cout << "Live integrated weather_forecast for " << location << " (2 days):\n" << live << '\n';
        }
        catch (const std::exception &error)
        {
            std::cerr << "Live integrated weather_forecast failed: " << error.what() << '\n';
            return 7;
        }
    }

    std::cout << "Maya Agent web-search fixtures passed.\n";
    return 0;
}
