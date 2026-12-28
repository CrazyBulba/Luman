            const QVariantMap s = cmd.params;
            const int timeout = cmd.timeoutMs;
            const bool motion = DeviceCommand::motionTimeoutMs(s) > 0;

            // SetWaveLength itself switches the grating. Calling setTurret
            // before it races with the wavelength command and the turret
            // returns to the previous position.
            const bool wlSetsGrating = s.contains("WL") && s.contains("GR");
            if (s.contains("GR") && !wlSetsGrating)
                m_mono->setTurret(s.value("GR").toInt());

            if (s.contains("WL"))
                m_mono->setWL(s.value("WL").toFloat(), s.value("GR", 0).toInt(), false);