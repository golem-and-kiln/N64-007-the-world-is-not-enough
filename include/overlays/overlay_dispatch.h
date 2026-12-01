#ifndef OVERLAY_DISPATCH_H
#define OVERLAY_DISPATCH_H

#include "common.h"

/* Resident Musyx / DMA cache invalidation routine (0x800CEEE0). */
OpaquePtr Musyx_InvalidateDCache(OpaquePtr start_ptr, OpaquePtr end_ptr);

/* Dynamically loaded stage tick overlay entry points invoked by Actor_UpdateAll. */
void Overlay_Courier_Tick(void); /* Overlay 0x80118098 */
void Overlay_KingRansom_Tick(void); /* Overlay 0x801177D4 */
void Overlay_ThamesChase_Tick(void); /* Overlay 0x80117740 */
void Overlay_UndergroundLair_Tick(void); /* Overlay 0x801177B0 */
void Overlay_ColdReception_Tick(void); /* Overlay 0x801177AC */
void Overlay_NightWatch_Tick(void); /* Overlay 0x80118110 */
void Overlay_Masquerade_Tick(void); /* Overlay 0x80117B58 */
void Overlay_Walkways1_Tick(void); /* Overlay 0x80117A18 */
void Overlay_Walkways2_Tick(void); /* Overlay 0x80118228 */
void Overlay_Turncoat_Tick(void); /* Overlay 0x80117740 */
void Overlay_FallingOut_Tick(void); /* Overlay 0x80117740 */
void Overlay_MidnightDeparture_Tick(void); /* Overlay 0x80117740 */
void Overlay_Meltdown_Tick(void); /* Overlay 0x801181B0 */
void Overlay_NewDay_Tick(void); /* Overlay 0x80117740 */
void Overlay_StagePostUpdate(void); /* Overlay 0x8011E634 */

/* Dynamically loaded stage guard-event overlay dispatch handlers. */
s32 Overlay_Courier_GuardEvt1(void *guard, s32 event_id); /* Overlay 0x80117740 */
s32 Overlay_Courier_GuardEvt2(void *guard, s32 event_id); /* Overlay 0x80117C9C */
s32 Overlay_Courier_GuardEvt3(void *guard, s32 event_id); /* Overlay 0x80117DDC */
s32 Overlay_Courier_GuardEvt4(void *guard, s32 event_id); /* Overlay 0x80117EF8 */
s32 Overlay_KingRansom_GuardEvt1(void *guard, s32 event_id); /* Overlay 0x80117740 */
s32 Overlay_KingRansom_GuardEvt2(void *guard, s32 event_id); /* Overlay 0x80117918 */
s32 Overlay_KingRansom_GuardEvt3(void *guard, s32 event_id); /* Overlay 0x80117A68 */
s32 Overlay_KingRansom_GuardEvt4(void *guard, s32 event_id); /* Overlay 0x801178DC */
s32 Overlay_KingRansom_GuardEvt5(void *guard, s32 event_id); /* Overlay 0x80117C18 */
s32 Overlay_KingRansom_GuardEvt6(void *guard, s32 event_id); /* Overlay 0x80117C54 */
s32 Overlay_KingRansom_GuardEvt7(void *guard, s32 event_id); /* Overlay 0x80117DB8 */
s32 Overlay_KingRansom_GuardEvt8(void *guard, s32 event_id); /* Overlay 0x80117F1C */
s32 Overlay_KingRansom_GuardEvt9(void *guard, s32 event_id); /* Overlay 0x80118588 */
s32 Overlay_KingRansom_GuardEvt10(void *guard, s32 event_id); /* Overlay 0x801185AC */
s32 Overlay_KingRansom_GuardEvt11(void *guard, s32 event_id); /* Overlay 0x8011877C */
s32 Overlay_ThamesChase_GuardEvt1(void *guard, s32 event_id); /* Overlay 0x80117920 */
s32 Overlay_ThamesChase_GuardEvt2(void *guard, s32 event_id); /* Overlay 0x80117E50 */
s32 Overlay_ThamesChase_GuardEvt3(void *guard, s32 event_id); /* Overlay 0x80118034 */
s32 Overlay_ThamesChase_GuardEvt4(void *guard, s32 event_id); /* Overlay 0x80118E8C */
s32 Overlay_ThamesChase_GuardEvt5(void *guard, s32 event_id); /* Overlay 0x80119050 */
s32 Overlay_ThamesChase_GuardEvt6(void *guard, s32 event_id); /* Overlay 0x801191DC */
s32 Overlay_ThamesChase_GuardEvt7(void *guard, s32 event_id); /* Overlay 0x8011945C */
s32 Overlay_ThamesChase_GuardEvt8(void *guard, s32 event_id); /* Overlay 0x801197E4 */
s32 Overlay_ThamesChase_GuardEvt9(void *guard, s32 event_id); /* Overlay 0x80119840 */
s32 Overlay_ThamesChase_GuardEvt10(void *guard, s32 event_id); /* Overlay 0x80119BD4 */
s32 Overlay_ThamesChase_GuardEvt11(void *guard, s32 event_id); /* Overlay 0x80119C6C */
s32 Overlay_ThamesChase_GuardEvt12(void *guard, s32 event_id); /* Overlay 0x80119CD0 */
s32 Overlay_ThamesChase_GuardEvt13(void *guard, s32 event_id); /* Overlay 0x80117C04 */
s32 Overlay_ThamesChase_GuardEvt14(void *guard, s32 event_id); /* Overlay 0x80117CEC */
s32 Overlay_ThamesChase_GuardEvt15(void *guard, s32 event_id); /* Overlay 0x80117C78 */
s32 Overlay_ThamesChase_GuardEvt16(void *guard, s32 event_id); /* Overlay 0x80119D88 */
s32 Overlay_UndergroundLair_GuardEvt1(void *guard, s32 event_id); /* Overlay 0x80117740 */
s32 Overlay_UndergroundLair_GuardEvt3(void *guard, s32 event_id); /* Overlay 0x801178D4 */
s32 Overlay_ColdReception_GuardEvt1(void *guard, s32 event_id); /* Overlay 0x80117740 */
s32 Overlay_ColdReception_GuardEvt2(void *guard, s32 event_id); /* Overlay 0x8011775C */
s32 Overlay_ColdReception_GuardEvt3(void *guard, s32 event_id); /* Overlay 0x80117A64 */
s32 Overlay_ColdReception_GuardEvt5(void *guard, s32 event_id); /* Overlay 0x80117BB8 */
s32 Overlay_ColdReception_GuardEvt6(void *guard, s32 event_id); /* Overlay 0x80117C8C */
s32 Overlay_ColdReception_GuardEvt7(void *guard, s32 event_id); /* Overlay 0x80117E68 */
s32 Overlay_NightWatch_GuardEvt2(void *guard, s32 event_id); /* Overlay 0x80117740 */
s32 Overlay_NightWatch_GuardEvt4(void *guard, s32 event_id); /* Overlay 0x8011859C */
s32 Overlay_NightWatch_GuardEvt5(void *guard, s32 event_id); /* Overlay 0x8011917C */
s32 Overlay_NightWatch_GuardEvt6(void *guard, s32 event_id); /* Overlay 0x801192D8 */
s32 Overlay_NightWatch_GuardEvt7(void *guard, s32 event_id); /* Overlay 0x80119494 */
s32 Overlay_NightWatch_GuardEvt8(void *guard, s32 event_id); /* Overlay 0x801194FC */
s32 Overlay_NightWatch_GuardEvt9(void *guard, s32 event_id); /* Overlay 0x80119568 */
s32 Overlay_NightWatch_GuardEvt10(void *guard, s32 event_id); /* Overlay 0x8011960C */
s32 Overlay_NightWatch_GuardEvt11(void *guard, s32 event_id); /* Overlay 0x80119694 */
s32 Overlay_NightWatch_GuardEvt12(void *guard, s32 event_id); /* Overlay 0x801197B4 */
s32 Overlay_NightWatch_GuardEvt13(void *guard, s32 event_id); /* Overlay 0x80119824 */
s32 Overlay_NightWatch_GuardEvt14(void *guard, s32 event_id); /* Overlay 0x80119840 */
s32 Overlay_Walkways1_GuardEvt2(void *guard, s32 event_id); /* Overlay 0x8011795C */
s32 Overlay_Walkways1_GuardEvt3(void *guard, s32 event_id); /* Overlay 0x801179F4 */
s32 Overlay_Walkways1_GuardEvt4(void *guard, s32 event_id); /* Overlay 0x80117A48 */
s32 Overlay_Walkways1_GuardEvt5(void *guard, s32 event_id); /* Overlay 0x80117B0C */
s32 Overlay_Walkways1_GuardEvt6(void *guard, s32 event_id); /* Overlay 0x80117B80 */
s32 Overlay_Walkways1_GuardEvt7(void *guard, s32 event_id); /* Overlay 0x80117DEC */
s32 Overlay_Walkways1_GuardEvt8(void *guard, s32 event_id); /* Overlay 0x80117EC0 */
s32 Overlay_Walkways2_GuardEvt1(void *guard, s32 event_id); /* Overlay 0x80117740 */
s32 Overlay_Walkways2_GuardEvt2(void *guard, s32 event_id); /* Overlay 0x80118014 */
s32 Overlay_Walkways2_GuardEvt3(void *guard, s32 event_id); /* Overlay 0x80118074 */
s32 Overlay_Turncoat_GuardEvt1(void *guard, s32 event_id); /* Overlay 0x80117A54 */
s32 Overlay_Turncoat_GuardEvt12(void *guard, s32 event_id); /* Overlay 0x80117AEC */
s32 Overlay_FallingOut_GuardEvt1(void *guard, s32 event_id); /* Overlay 0x80117740 */
s32 Overlay_FallingOut_GuardEvt3(void *guard, s32 event_id); /* Overlay 0x801178A4 */
s32 Overlay_FallingOut_GuardEvt4(void *guard, s32 event_id); /* Overlay 0x8011851C */
s32 Overlay_FallingOut_GuardEvt5(void *guard, s32 event_id); /* Overlay 0x8011858C */
s32 Overlay_MidnightDeparture_GuardEvt1(void *guard, s32 event_id); /* Overlay 0x80117740 */
s32 Overlay_MidnightDeparture_GuardEvt2(void *guard, s32 event_id); /* Overlay 0x8011777C */
s32 Overlay_MidnightDeparture_GuardEvt3(void *guard, s32 event_id); /* Overlay 0x801177B8 */
s32 Overlay_MidnightDeparture_GuardEvt4(void *guard, s32 event_id); /* Overlay 0x801178B8 */
s32 Overlay_MidnightDeparture_GuardEvt5(void *guard, s32 event_id); /* Overlay 0x801179B8 */
s32 Overlay_Meltdown_GuardEvt1(void *guard, s32 event_id); /* Overlay 0x80117800 */
s32 Overlay_Meltdown_GuardEvt2(void *guard, s32 event_id); /* Overlay 0x80117848 */
s32 Overlay_Meltdown_GuardEvt3(void *guard, s32 event_id); /* Overlay 0x80117850 */
s32 Overlay_NewDay_GuardEvt2(void *guard, s32 event_id); /* Overlay 0x8011781C */
s32 Overlay_NewDay_GuardEvt3(void *guard, s32 event_id); /* Overlay 0x801178D0 */
s32 Overlay_NewDay_GuardEvt4(void *guard, s32 event_id); /* Overlay 0x80117974 */
s32 Overlay_NewDay_GuardEvt5(void *guard, s32 event_id); /* Overlay 0x80117A28 */

#endif /* OVERLAY_DISPATCH_H */
