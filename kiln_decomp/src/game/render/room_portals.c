/* Modular unit render/room_portals: RoomPortal_AllocLink and helpers. */

#include "game_api.h"
#include "render/models_and_anim.h"


RenderPortalLink *RoomPortal_AllocLinkNode(void *portal_def) {
    RenderPortalLink *link = Render_PtrAsPortalLink(Render_AllocTaggedPtr(0x2C, 0x15));
    link->next = Render_PtrAsPortalLink(portal_def);
    link->target_room = NULL;
    link->portal_flags = 0;
    link->door_visual = NULL;
    return link;
}

void RoomPortal_AllocLink(void * portal_def) {
    RoomPortal_AllocLinkNode(portal_def);
}
