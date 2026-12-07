#include "portal-chunk-stream.h"
#include <algorithm>
#include <cassert>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

static std::string oldRender(std::string s, const std::vector<PortalToken>& tokens) {
    for (const auto& t : tokens) {
        const std::string name(t.name), value(t.value, t.valueLength);
        size_t p = 0;
        while ((p = s.find(name, p)) != std::string::npos) {
            s.replace(p, name.size(), value);
            p += value.size();
        }
    }
    return s;
}
static std::string readAll(PortalChunkStream& stream, size_t chunk) {
    std::vector<uint8_t> buffer(chunk);
    std::string output;
    for (;;) {
        const size_t n = stream.read(buffer.data(), buffer.size(), output.size());
        assert(n <= chunk);
        if (!n) break;
        output.append(reinterpret_cast<char*>(buffer.data()), n);
    }
    return output;
}
static void verify(const std::string& input, const std::vector<PortalToken>& tokens,
                   const std::string& expected) {
    for (size_t chunk : {1u, 2u, 3u, 7u, 31u, 512u, 1460u, 8192u}) {
        PortalChunkStream s(input.data(), input.size(), tokens.data(), tokens.size());
        assert(readAll(s, chunk) == expected);
        uint8_t b[17];
        const size_t offset = expected.size() / 2;
        size_t n = s.read(b, sizeof(b), offset);
        assert(std::string(reinterpret_cast<char*>(b), n) == expected.substr(offset, sizeof(b)));
        n = s.read(b, sizeof(b), offset); // retry same rendered offset
        assert(std::string(reinterpret_cast<char*>(b), n) == expected.substr(offset, sizeof(b)));
        assert(s.read(b, sizeof(b), expected.size() + 1) == 0);
    }
    PortalChunkStream a(input.data(), input.size(), tokens.data(), tokens.size());
    PortalChunkStream b(input.data(), input.size(), tokens.data(), tokens.size());
    uint8_t buf[13];
    assert(a.read(buf, sizeof(buf), 0) == std::min(sizeof(buf), expected.size()));
    assert(readAll(b, 3) == expected); // independent concurrent cursors
    assert(readAll(a, 7) == expected);
}
int main(int argc, char** argv) {
    const std::vector<PortalToken> tokens = {
        {"%A%", "&lt;A&amp;B&gt;", 15}, {"%EMPTY%", "", 0},
        {"%B%", "xyz", 3}, {"%NEST%", "%B%", 3}
    };
    const std::string small = "100% %3E %UNKNOWN% %A% %EMPTY%%B% %% %NEST% %";
    // Exact length is calculated from the C strings, not hard-coded.
    auto t = tokens;
    for (auto& v : t) v.valueLength = strlen(v.value);
    const std::string expected = "100% %3E %UNKNOWN% &lt;A&amp;B&gt; xyz %% %B% %";
    verify(small, t, expected);
    verify(std::string(72000, 'x') + small, t, std::string(72000, 'x') + expected);
    verify("%EMPTY%", t, "");
    verify("", t, "");
    assert(argc == 2);
    std::ifstream f(argv[1], std::ios::binary);
    assert(f);
    const std::string file((std::istreambuf_iterator<char>(f)), {});
    const std::string marker = "R\"HTML(";
    const auto start = file.find(marker);
    const auto end = file.find(")HTML\"", start);
    assert(start != std::string::npos && end != std::string::npos);
    const std::string page = file.substr(start + marker.size(), end - start - marker.size());
    const char* names[] = {"%WIFISSID%", "%MQTTSERVER%", "%APSSID%", "%FACTORY%", "%APFACTORY%", "%SECCLS%", "%SECTXT%", "%MQTTPORT%", "%MQTTUSER%", "%HIGHTEMP%", "%LOWTEMP%", "%TEMPHYST%", "%PWMN%", "%PWMP%", "%CACERTSTATE%", "%PUBSECSOPTS%", "%MQTTCITY%", "%MQTTSITE%", "%MQTTOPER%", "%MQTTSUBSYS%", "%CLIENTID%", "%MAC%", "%TOPICPUB%", "%TOPICSUB%", "%OPEROPTS%", "%SUBSYSOPTS%", "%TZOPTS%"};
    std::vector<std::string> vals;
    for (size_t i = 0; i < sizeof(names)/sizeof(names[0]); ++i)
        vals.push_back(i % 4 == 0 ? "" : "&lt;fixture-" + std::to_string(i) + "&amp;&quot;100%25");
    std::vector<PortalToken> actual;
    for (size_t i = 0; i < vals.size(); ++i)
        actual.push_back({names[i], vals[i].c_str(), vals[i].size()});
    const auto rendered = oldRender(page, actual);
    verify(page, actual, rendered);
    std::cout << "PASS: exact rendered HTML (" << rendered.size()
              << " bytes); chunk sizes 1..8192; literals, empty/long stream, retry, independent cursors.\n";
}
