#include "monoworker.h"

MonoWorker::MonoWorker(QObject* parent)
    : DeviceWorker(parent)
{
    m_dm160 = new DevCtrl;
    m_ms7504 = new DevCtrl;
}

MonoWorker::~MonoWorker()
{
    delete m_dm160;
    delete m_ms7504;
}

bool MonoWorker::execute(const DeviceCommand& cmd)
{
    DevCtrl* dev = nullptr;
    if (cmd.device.contains("DM160", Qt::CaseInsensitive))
        dev = m_dm160;
    else if (cmd.device.contains("MS7504", Qt::CaseInsensitive))
        dev = m_ms7504;

    if (!dev)
    {
        emit error(QString("MonoWorker: unknown device %1").arg(cmd.device));
        return false;
    }

    switch (cmd.type)
    {
    case DeviceCommand::Type::SetAll:
    {
        // Delegate to existing high-level logic via params
        // Full setAll body will be moved here in next steps
        if (cmd.params.contains("WL"))
            dev->setWL(cmd.params.value("WL").toFloat(),
                       cmd.params.value("GR", 0).toInt(), false);
        // ... other parameters (filter, shutter, slits, mirror) follow the same pattern
        dev->waitForDevice(cmd.timeoutMs);
        return true;
    }
    case DeviceCommand::Type::WaitForDevice:
        return dev->waitForDevice(cmd.timeoutMs);
    case DeviceCommand::Type::Read:
    {
        // readback happens in orchestrator after commandFinished
        return true;
    }
    default:
        if (cmd.action)
        {
            cmd.action();
            return true;
        }
        emit error(QString("MonoWorker: unhandled command type for %1").arg(cmd.description));
        return false;
    }
}
