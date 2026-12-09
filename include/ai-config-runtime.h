#pragma once
namespace ai_cfg {
// Called exclusively by the Arduino setup/loop owner, outside stateMutex.
void bootInspect();
void diagnosticsTick();
bool factoryResetAi();
}
