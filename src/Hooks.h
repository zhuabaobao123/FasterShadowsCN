#pragma once

namespace Hooks
{
    // Installs the GetProcAddress shim in FasterShadows.dll. Safe to call
    // repeatedly; returns true once the shims are active.
    bool Install();

    bool Installed();
}
