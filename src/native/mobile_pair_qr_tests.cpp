#include "mobile_pair_payload.h"
#include "../third_party/qrcodegen/qrcodegen.hpp"
#include <cassert>
#include <fstream>
#include <cstdint>

int wmain(int argc, wchar_t **argv)
{
    assert(argc == 3);
    using namespace maya_pair_qr;
    const std::wstring pin(64, L'A'), code(32, L'B');
    assert(ValidIpv4(L"192.168.1.20") && !ValidIpv4(L"192.168.01.20") &&
           !ValidIpv4(L"256.1.2.3") && !ValidIpv4(L"1.2.3") && !ValidIpv4(L"1.2.3.4.5"));
    assert(LanIpv4(L"10.2.3.4") && LanIpv4(L"172.16.0.1") && LanIpv4(L"172.31.255.254") &&
           LanIpv4(L"192.168.1.20"));
    assert(!LanIpv4(L"127.0.0.1") && !LanIpv4(L"8.8.8.8") && !LanIpv4(L"172.32.0.1") &&
           Payload(L"8.8.8.8", 8765, pin, code).empty());
    assert(Payload(L"127.0.0.1", 0, pin, code).empty());
    assert(Payload(L"127.0.0.1", 1234, L"invalid", code).empty());
    const auto payload = Payload(L"192.168.1.20", 43210, pin, code);
    assert(!payload.empty());
    std::ofstream text(argv[2], std::ios::binary);
    text << payload; text.close();
    const auto qr = qrcodegen::QrCode::encodeText(payload.c_str(), qrcodegen::QrCode::Ecc::HIGH);
    constexpr int scale = 5, border = 4;
    const int size = (qr.getSize() + border * 2) * scale;
    const int stride = (size * 3 + 3) & ~3;
    std::ofstream image(argv[1], std::ios::binary);
    auto u16 = [&](uint16_t v) { image.write(reinterpret_cast<const char *>(&v), 2); };
    auto u32 = [&](uint32_t v) { image.write(reinterpret_cast<const char *>(&v), 4); };
    u16(0x4d42); u32(54 + stride * size); u32(0); u32(54);
    u32(40); u32(size); u32(size); u16(1); u16(24); u32(0); u32(stride * size);
    u32(0); u32(0); u32(0); u32(0);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            const int col = x / scale - border, row = (size - 1 - y) / scale - border;
            const int center = qr.getSize() / 2;
            const bool backing = col >= center - 4 && col <= center + 4 && row >= center - 4 && row <= center + 4;
            const char v = !backing && col >= 0 && row >= 0 && col < qr.getSize() && row < qr.getSize() &&
                           qr.getModule(col, row) ? 0 : static_cast<char>(255);
            image.write(&v, 1); image.write(&v, 1); image.write(&v, 1);
        }
        for (int p = size * 3; p < stride; ++p) image.put(0);
    }
    return image && text ? 0 : 1;
}
