#ifndef MONOWORKER_H
#define MONOWORKER_H

#include "deviceworker.h"
#include "devctrl/devctrl.h"

/**
 * Worker for monochromators (DM160 + MS7504).
 * Owns the DevCtrl instances and executes commands in the Mono Thread.
 */
class MonoWorker : public DeviceWorker
{
    Q_OBJECT
public:
    explicit MonoWorker(QObject* parent = nullptr);
    ~MonoWorker() override;

    DevCtrl* dm160() const { return m_dm160; }
    DevCtrl* ms7504() const { return m_ms7504; }

protected:
    bool execute(const DeviceCommand& cmd) override;

private:
    DevCtrl* m_dm160 = nullptr;
    DevCtrl* m_ms7504 = nullptr;
};

#endif // MONOWORKER_H
