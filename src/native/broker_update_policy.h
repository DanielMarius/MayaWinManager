#pragma once

#include <string_view>

inline const char *NativeBrokerUpdateReleaseOperation(bool supportsLiveMayaOnlySwitch,
                                                      bool mayaWasRunningBeforeBroker,
                                                      bool modelWasLoadedBeforeBroker) noexcept
{
    if (supportsLiveMayaOnlySwitch) return "switch-to-maya";
    return mayaWasRunningBeforeBroker && modelWasLoadedBeforeBroker ? "disable" : nullptr;
}

inline bool NativeBrokerUpdatePreflightAllows(bool brokerReady, bool mediaLease,
                                              bool profileMatches, bool modelStateKnown,
                                              bool modelLoaded) noexcept
{
    return brokerReady && !mediaLease && profileMatches && modelStateKnown && modelLoaded;
}

inline bool NativeBrokerUpdateRestorationMatches(bool brokerProcessPresent, bool brokerReady,
                                                 bool profileMatches, bool modelStateKnown,
                                                 bool modelLoaded, std::string_view expectedModel,
                                                 std::string_view actualModel) noexcept
{
    return brokerProcessPresent && brokerReady && profileMatches && modelStateKnown && modelLoaded &&
           !expectedModel.empty() && expectedModel == actualModel;
}
