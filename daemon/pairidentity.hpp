#pragma once

#include <QString>

#include "deviceinfo.hpp"
#include "enums.h"
#include "logger.h"

// Decides which pair the name, model and battery the daemon holds belong to, when more than one pair is around.
namespace PairIdentity
{
    using AirpodsTrayApp::Enums::AirPodsModel;

    // Past the 1200 ms the media controller waits, so its pause and profile change land on the pair that left the ears.
    inline constexpr int outOfEarsSettleMs = 1500;

    // An empty owner means the state came from settings or BLE, not from a control link, so it cannot be trusted for this pair.
    inline bool stateBelongsTo(const QString &stateOwner, const QString &connectingAddress)
    {
        return !stateOwner.isEmpty()
            && stateOwner.compare(connectingAddress, Qt::CaseInsensitive) == 0;
    }

    // Pods in a case link for a second or two when the lid opens, and that must not take the link from the pair being worn.
    inline bool wornPairKeepsControlLink(bool controlLinkUp, bool podInEar,
                                         const QString &linkedAddress, const QString &connectingAddress)
    {
        return controlLinkUp && podInEar && !stateBelongsTo(linkedAddress, connectingAddress);
    }

    // The stored IRK resolves only the pair that handed it over, which need not be the pair that is connected.
    inline bool advertIsFromOtherPair(bool pairConnected, AirPodsModel connectedModel, AirPodsModel advertModel)
    {
        return pairConnected
            && connectedModel != AirPodsModel::Unknown
            && advertModel != AirPodsModel::Unknown
            && advertModel != connectedModel;
    }

    // Some pairs never send AAP metadata, so BlueZ's name and Modalias are their only identity until it arrives. Returns true when it set the model.
    inline bool adoptBluezIdentity(DeviceInfo &info, const QString &name, const QString &modalias)
    {
        if (info.deviceName().isEmpty()) {
            info.setDeviceName(name);
        }
        if (info.model() != AirPodsModel::Unknown) {
            return false;
        }
        const AirPodsModel model = AirpodsTrayApp::Enums::modelFromModalias(modalias);
        if (model == AirPodsModel::Unknown) {
            LOG_WARN("BlueZ Modalias " << modalias << " names no known AirPods model");
            return false;
        }
        info.setModel(model);
        return true;
    }
}
