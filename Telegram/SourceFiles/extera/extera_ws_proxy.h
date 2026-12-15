#pragma once

namespace Extera::WsProxy {

[[nodiscard]] bool Available();
[[nodiscard]] bool Enabled();
void Start();
void Shutdown();
void SetEnabled(bool enabled);
void Restart();

} // namespace Extera::WsProxy
