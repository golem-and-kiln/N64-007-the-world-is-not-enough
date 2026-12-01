#ifndef OVERLAY_DISPATCH_H
#define OVERLAY_DISPATCH_H

#include "common.h"

/* Resident Musyx / DMA cache invalidation routine (0x800CEEE0). */
OpaquePtr Musyx_InvalidateDCache(OpaquePtr start_ptr, OpaquePtr end_ptr);

/* Dynamically loaded stage tick overlay entry points invoked by Actor_UpdateAll. */
void Ovl01_Multiplayer_TickMatchHudFrame(void);
void Ovl02_Mission_TickStage(void);
void Ovl04_Mission_TickStage(void);
void Ovl05_Mission_TickStage(void);
void Ovl06_Mission_TickStage(void);
void Ovl07_Mission_TickStage(void);
void Ovl08_Mission_TickStage(void);
void Ovl09_Mission_TickStage(void);
void Ovl10_Mission_TickStage(void);
void Ovl11_Mission_TickStage(void);
void Ovl12_Mission_TickStage(void);
void Ovl13_Mission_TickStage(void);
void Ovl14_Mission_TickStage(void);
void Ovl15_Mission_TickStage(void);

/* Dynamically loaded stage guard-event overlay dispatch handlers. */
s32 Ovl03_Mission_UpdateEscortVip(void *actor);
s32 Ovl03_Mission_UpdateConsoleA(void *actor);
s32 Ovl03_Mission_UpdateConsoleB(void *actor);
s32 Ovl03_Mission_UpdateSecurityTrigger(void *actor);
s32 Ovl05_Mission_UpdateGuardA(void *actor);
s32 Ovl05_Mission_UpdatePatrolGuard(void *actor);
s32 Ovl05_Mission_UpdateGuardB(void *actor);
s32 Ovl05_Mission_UpdateGuardAlertA(void *actor);
s32 Ovl05_Mission_UpdateGuardAlertB(void *actor);
s32 Ovl05_Mission_UpdateDialogGuardA(void *actor);
s32 Ovl05_Mission_UpdateDialogGuardB(void *actor);
s32 Ovl05_Mission_UpdateCourierNpc(void *actor);
s32 Ovl05_Mission_CheckStealthFailure(void);
s32 Ovl05_Mission_UpdateTargetNpc(void *actor);
s32 Ovl05_Mission_UpdateSecureTerminal(void *actor);
s32 Ovl02_Mission_UpdateHostageA(void *actor);
s32 Ovl02_Mission_UpdateGuardA(void *actor);
s32 Ovl02_Mission_UpdateEscortTarget(void *actor);
s32 Ovl02_Mission_UpdateSecurityChief(void *actor);
s32 Ovl02_Mission_UpdateGuardB(void *actor);
s32 Ovl02_Mission_UpdateAlarmGuard(void *actor);
s32 Ovl02_Mission_UpdateVaultSwitch(void *actor);
s32 Ovl02_Mission_CheckBriefcaseTrigger(void *actor);
s32 Ovl02_Mission_CheckSafeDoor(void *actor);
s32 Ovl02_Mission_TriggerBombDetonation(void *actor);
s32 Ovl02_Mission_UpdateKeycardDoor(void *actor);
s32 Ovl02_Mission_UpdateTerminalSwitch(void *actor);
s32 Ovl02_Mission_HandleScientistDialogA(void *actor);
s32 Ovl02_Mission_UpdateHostageB(void *actor);
s32 Ovl02_Mission_HandleScientistDialogB(void *actor);
s32 Ovl02_Mission_UpdateEscapeDoor(void *actor);
s32 Ovl13_Mission_UpdateDoorTrigger(void *actor);
s32 Ovl13_Mission_TriggerPipeBurst(void *actor);
s32 Ovl06_Mission_ResetPanelState(void *actor);
s32 Ovl06_Mission_TickStageObjectives(void *actor);
s32 Ovl06_Mission_UpdateSwitchTrigger(void *actor);
s32 Ovl06_Mission_UpdateGuardA(void *actor);
s32 Ovl06_Mission_UpdateLockMechanism(void *actor);
s32 Ovl06_Mission_UpdateRadioRelay(void *actor);
s32 Ovl04_Mission_UpdateAllyAi(void *actor);
s32 Ovl04_Mission_UpdateSecondaryVip(void *actor);
s32 Ovl04_Mission_UpdateDoorTrigger(void *actor);
s32 Ovl04_Mission_UpdateGuardA(void *actor);
s32 Ovl04_Mission_UpdateSwitchA(void *actor);
s32 Ovl04_Mission_UpdateSwitchB(void *actor);
s32 Ovl04_Mission_UpdateTerminalA(void *actor);
s32 Ovl04_Mission_UpdateTrainDoor(void *actor);
s32 Ovl04_Mission_UpdateValveControl(void *actor);
s32 Ovl04_Mission_UpdateCheckpointTrigger(void *actor);
s32 Ovl04_Mission_ClearLockoutState(void *actor);
s32 Ovl04_Mission_UpdateGuardB(void *actor);
s32 Ovl09_Mission_CheckTimedObjective(void *actor);
s32 Ovl09_Mission_CheckDifficultyTrigger(void *actor);
s32 Ovl09_Mission_UpdateBriefingActor(void *actor);
s32 Ovl09_Mission_CheckObjectiveFlag(void *actor);
s32 Ovl09_Mission_UpdateElevatorSwitch(void *actor);
s32 Ovl09_Mission_UpdateHatchControl(void *actor);
s32 Ovl09_Mission_UpdateExitTrigger(void *actor);
s32 Ovl07_Mission_UpdateVipHostage(void *actor);
s32 Ovl07_Mission_UpdateObjectiveSwitch(void *actor);
s32 Ovl07_Mission_UpdateSecurityConsole(void *actor);
s32 Ovl08_Mission_UpdateSecuritySwitch(void *actor);
s32 Ovl08_Mission_UpdateTerminalTrigger(void *actor);
s32 Ovl14_Mission_UpdateSwitchA(void *actor);
s32 Ovl14_Mission_UpdateGuardTrigger(void *actor);
s32 Ovl14_Mission_UpdateHatchSwitch(void *actor);
s32 Ovl14_Mission_UpdateBulkheadDoor(void *actor);
s32 Ovl15_Mission_UpdateControlSwitchA(void *actor);
s32 Ovl15_Mission_UpdateControlSwitchB(void *actor);
s32 Ovl15_Mission_UpdateReactorRodA(void *actor);
s32 Ovl15_Mission_UpdateReactorRodB(void *actor);
s32 Ovl15_Mission_UpdateFinalSwitch(void *actor);
s32 Ovl11_Mission_TriggerAlertDoor(void *actor);
s32 Ovl11_Mission_NoopCallback(void);
s32 Ovl11_Mission_UpdateReactorValve(void *actor);
s32 Ovl10_Mission_UpdateGuardTrigger(void *actor);
s32 Ovl10_Mission_UpdateConsoleA(void *actor);
s32 Ovl10_Mission_UpdateConsoleB(void *actor);
s32 Ovl10_Mission_UpdateEscapeDoor(void *actor);

#endif /* OVERLAY_DISPATCH_H */
