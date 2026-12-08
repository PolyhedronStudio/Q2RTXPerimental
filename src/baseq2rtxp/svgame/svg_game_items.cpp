/*
Copyright (C) 1997-2001 Id Software, Inc.

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
*/
#include "svgame/svg_local.h"
#include "svgame/svg_chase.h"

#include "svgame/svg_game_items.h"
#include "svgame/svg_trigger.h"
#include "svgame/svg_signalio.h"
#include "svgame/svg_usetargets.h"
#include "svgame/svg_utils.h"

#include "sharedgame/sg_entity_flags.h"
#include "sharedgame/sg_usetarget_hints.h"

#include "svgame/entities/svg_item_edict.h"
#include "svgame/player/svg_player_hud.h"
#include "svgame/player/svg_player_weapon.h"

// Needed for crowd configstring.
#include "svgame/entities/monster/svg_monster_testdummy_debug.h"


//void Weapon_Blaster(svg_base_edict_t *ent);
//void Weapon_Shotgun(svg_base_edict_t *ent);
void Weapon_Fists( svg_base_edict_t *ent, const bool processUserInputOnly );
void Weapon_Fists_Precached( const gitem_t *item );
void Weapon_Pistol_Glock19( svg_base_edict_t *ent, const bool processUserInputOnly );
void Weapon_Pistol_Glock19_Precached( const gitem_t *item );
void Weapon_Pistol_Beretta92( svg_base_edict_t *ent, const bool processUserInputOnly );
void Weapon_Pistol_Beretta92_Precached( const gitem_t *item );
//void Weapon_SuperShotgun(svg_base_edict_t *ent);
//void Weapon_Machinegun(svg_base_edict_t *ent);
//void Weapon_Chaingun(svg_base_edict_t *ent);
//void Weapon_HyperBlaster(svg_base_edict_t *ent);
//void Weapon_RocketLauncher(svg_base_edict_t *ent);
//void Weapon_Grenade(svg_base_edict_t *ent);
//void Weapon_GrenadeLauncher(svg_base_edict_t *ent);
//void Weapon_Railgun(svg_base_edict_t *ent);
//void Weapon_BFG(svg_base_edict_t *ent);
//void Weapon_FlareGun(svg_base_edict_t *ent);

// for passing into *info member of gitem_t.
extern weapon_item_info_t fistsItemInfo;
extern weapon_item_info_t pistolGlock19ItemInfo;
extern weapon_item_info_t pistolBeretta92ItemInfo;


static constexpr int32_t HEALTH_IGNORE_MAX = 1;
static constexpr int32_t HEALTH_TIMED = 2;


/**
*
*
*
*   Inventory Items:
*
*
*
**/
/**
*   @brief
**/
void SVG_Inventory_SelectNextItem( svg_base_edict_t *ent, int itflags ) {
    svg_client_t *cl;
    int         i, index;
    gitem_t *it;

    cl = ent->client;

    if ( cl->chase_target ) {
        SVG_ChaseCam_Next( ent );
        return;
    }

    // scan  for the next valid one
    for ( i = 1; i <= MAX_ITEMS; i++ ) {
        index = ( cl->pers.selected_item + i ) % MAX_ITEMS;
        if ( !cl->pers.inventory[ index ] )
            continue;
        it = &itemlist[ index ];
        if ( !it->use )
            continue;
        if ( !( it->flags & itflags ) )
            continue;

        cl->pers.selected_item = index;
        return;
    }

    cl->pers.selected_item = -1;
}

/**
*   @brief
**/
void SVG_Inventory_SelectPrevItem( svg_base_edict_t *ent, int itflags ) {
    svg_client_t *cl;
    int         i, index;
    gitem_t *it;

    cl = ent->client;

    if ( cl->chase_target ) {
        SVG_ChaseCam_Previous( ent );
        return;
    }

    // scan  for the next valid one
    for ( i = 1; i <= MAX_ITEMS; i++ ) {
        index = ( cl->pers.selected_item + MAX_ITEMS - i ) % MAX_ITEMS;
        if ( !cl->pers.inventory[ index ] )
            continue;
        it = &itemlist[ index ];
        if ( !it->use )
            continue;
        if ( !( it->flags & itflags ) )
            continue;

        cl->pers.selected_item = index;
        return;
    }

    cl->pers.selected_item = -1;
}
/**
*   @brief  Validates current selected item, if invalid, moves to the next valid item.
**/
void SVG_Inventory_ValidateSelectedItem( svg_base_edict_t *ent ) {
    svg_client_t *cl;

    cl = ent->client;

    if ( cl->pers.inventory[ cl->pers.selected_item ] )
        return;     // valid

    SVG_Inventory_SelectNextItem( ent, -1 );
}



/**
*
*
*   Item Inventory:
*
*
**/
/**
*	@brief	Will return a pointer to the matching index item, nullptr on failure.
*	@param	index	Item index in master list.
*	@return	Pointer to matched item or nullptr.
**/
const gitem_t *SVG_Item_GetByIndex( int index ) {
	/**
	*	Delegate to sharedgame item lookup.
	**/
	return SG_Item_GetByIndex( index );
}

/**
*	@brief	Will return a pointer to the matching classname item, nullptr on failure.
*	@param	classname	Classname string.
*	@return	Pointer to matched item or nullptr.
**/
const gitem_t *SVG_Item_FindByClassName( const char *classname ) {
	/**
	*	Delegate to sharedgame item lookup.
	**/
	return SG_Item_FindByClassName( classname );
}

/**
*	@brief	Will return a pointer to the matching pickup_name item, nullptr on failure.
*	@param	pickup_name	User-visible pickup text.
*	@return	Pointer to matched item or nullptr.
**/
const gitem_t *SVG_Item_FindByPickupName( const char *pickup_name ) {
	/**
	*	Delegate to sharedgame item lookup.
	**/
	return SG_Item_FindByPickupName( pickup_name );
}


//======================================================================
/**
*
*
*   Item Respawning:
*
*
**/
void SVG_Item_SetRespawn(svg_item_edict_t *ent, float delay)
{
    ent->flags |= FL_RESPAWN;
    ent->svFlags |= SVF_NOCLIENT;
    ent->solid = SOLID_NOT;
    ent->nextthink = level.time + QMTime::FromSeconds( delay );
    ent->SetThinkCallback( &svg_item_edict_t::onThink_Respawn );
    gi.linkentity(ent);
}

/**
*   @brief
**/
svg_item_edict_t *Drop_Item( svg_base_edict_t *ent, const gitem_t *item ) {
    svg_item_edict_t *dropped = nullptr;
    Vector3 forward = {}, right = {};
    Vector3 offset = {};

    dropped = g_edict_pool.AllocateNextFreeEdict<svg_item_edict_t>();

    dropped->classname = item->classname;
    dropped->item = item;
    dropped->spawnflags = DROPPED_ITEM;
    dropped->s.entityType = ET_ITEM;
    dropped->s.entityFlags = item->world_model_flags;
    dropped->s.renderfx = RF_GLOW;
    VectorSet( dropped->mins, -15, -15, -15 );
    VectorSet( dropped->maxs, 15, 15, 15 );
    gi.setmodel( dropped, dropped->item->world_model );
    dropped->solid = SOLID_TRIGGER;
    dropped->movetype = MOVETYPE_TOSS;
    dropped->SetTouchCallback( &svg_item_edict_t::onTouch_DropTempTouch );
    dropped->owner = ent;

    if ( ent->client ) {
        svg_trace_t trace;

		// Calculate forward and right vectors.
        QM_AngleVectors( ent->client->viewMove.viewAngles, &forward, &right, nullptr );
		// Set offset.
        VectorSet( offset, 24, 0, -16 );
		// Calculate drop origin.
        Vector3 dropOrigin = SVG_Util_ProjectSource( ent->currentOrigin, offset, forward, right );
		// Trace from current origin to drop origin.
        trace = SVG_Trace( ent->currentOrigin, dropped->mins, dropped->maxs, dropOrigin, ent, CONTENTS_SOLID );
		// Apply drop origin.
		SVG_Util_SetEntityOrigin( dropped, trace.endpos, true ); // VectorCopy( trace.endpos, dropped->s.origin );
    } else {
		// Calculate forward and right vectors.
        QM_AngleVectors( ent->currentAngles, &forward, &right, nullptr );
		SVG_Util_SetEntityOrigin( dropped, ent->currentOrigin, true );//VectorCopy( ent->s.origin, dropped->s.origin );
    }

    VectorScale( forward, 100, dropped->velocity );
    dropped->velocity[ 2 ] = 300;

    dropped->SetThinkCallback( &svg_item_edict_t::onTouch_DropMakeTouchable );
    dropped->nextthink = level.time + 1_sec;

    gi.linkentity( dropped );

    return static_cast<svg_item_edict_t *>( dropped );
}

/**
*   @brief
**/
void Drop_General(svg_base_edict_t *ent, gitem_t *item)
{
    Drop_Item(ent, item);
    ent->client->pers.inventory[ITEM_INDEX(item)]--;
    SVG_Inventory_ValidateSelectedItem(ent);
}



/**
*
*
*   Misc Item specific Pickup Callbacks:
*
*
**/



/**
*
*
*   Ammo:
*
*
**/
/**
*   @brief  Will attempt to add 'count' of item ammo to the entity's client inventory.
**/
const bool SVG_ItemAmmo_Add(svg_base_edict_t *ent, const gitem_t *item, const int32_t count)
{
    if (!ent->client)
        return false;

    int32_t max = 0;
    if ( item->tag == ITEM_TAG_AMMO_BULLETS_PISTOL ) {
        max = ent->client->pers.ammoCapacities.pistol;
    } else if ( item->tag == ITEM_TAG_AMMO_BULLETS_RIFLE ) {
        max = ent->client->pers.ammoCapacities.rifle;
    } else if ( item->tag == ITEM_TAG_AMMO_BULLETS_SMG ) {
        max = ent->client->pers.ammoCapacities.smg;
    } else if ( item->tag == ITEM_TAG_AMMO_BULLETS_SNIPER ) {
        max = ent->client->pers.ammoCapacities.sniper;
    } else if ( item->tag == ITEM_TAG_AMMO_SHELLS_SHOTGUN ) {
        max = ent->client->pers.ammoCapacities.shotgun;
    } else {
        return false;
    }

    // Acquire the item's inventory slot index.
    const int32_t index = ITEM_INDEX(item);

    // Return false if we're already at the max limit capacity.
    if ( ent->client->pers.inventory[ index ] == max ) {
        return false;
    }

    // Not at our limit yet, add the extra ammo count.
    ent->client->pers.inventory[index] += count;

    // Do a check and adjust to keep it within max limit capacity.
    if ( ent->client->pers.inventory[ index ] > max ) {
        ent->client->pers.inventory[ index ] = max;
    }

    // Succesfully added the extra ammo count.
    return true;
}

/**
*   @brief  Will (try to) 'pickup' the specified ammo item 'ent' and add it to the 'other' entity client's inventory.
**/
const bool Pickup_Ammo( svg_item_edict_t *itemEntity, svg_base_edict_t *other ) {
    // Count that is picked up.
    int32_t count = 0;
    
    // Special treatment for weapons with Deathmatch Flag Infinite Ammo.
    const bool isWeapon = ( itemEntity->item->flags & ITEM_FLAG_WEAPON );
    if ( ( isWeapon ) && ( (int)dmflags->value & DF_INFINITE_AMMO ) ) {
        count = 1000;
    // Use the entity's 'count' key field's value and override ent->item->quantity.
    } else if ( itemEntity->count ) {
        count = itemEntity->count;
    // Otherwise, use the specified item quantity.
    } else {
        count = itemEntity->item->quantity;
    }

    // Acquire the old inventory item count score.
    int32_t oldCount = other->client->pers.inventory[ ITEM_INDEX( itemEntity->item ) ];

    // Couldn't add ammo.
    if ( !SVG_ItemAmmo_Add( other, itemEntity->item, count ) ) {
        return false;
    }

    // If it is a weapon and we did NOT have it in our inventory yet:
    if (isWeapon && !oldCount) {
        //if (other->client->pers.weapon != itemEntity->item && (!deathmatch->value || other->client->pers.weapon == SVG_Item_FindByPickupName("blaster")))
        //    other->client->newweapon = itemEntity->item;
        if ( other->client->pers.weapon != itemEntity->item ) {
            other->client->newweapon = itemEntity->item;
        }
    }

    // Set an item respawn for DM mode.
    if ( !( itemEntity->spawnflags & ( DROPPED_ITEM | DROPPED_PLAYER_ITEM ) ) && ( deathmatch->value ) ) {
        SVG_Item_SetRespawn( itemEntity, 30 );
    }
    return true;
}

/**
*   @brief  Drops ammo.
**/
void Drop_Ammo(svg_base_edict_t *ent, const gitem_t *item) {
    int32_t index = ITEM_INDEX(item);
    svg_item_edict_t *dropped = Drop_Item(ent, item);
    if (ent->client->pers.inventory[index] >= item->quantity)
        dropped->count = item->quantity;
    else
        dropped->count = ent->client->pers.inventory[index];

    //if (ent->client->pers.weapon &&
    //    ent->client->pers.weapon->tag == AMMO_GRENADES &&
    //    item->tag == AMMO_GRENADES &&
    //    ent->client->pers.inventory[index] - dropped->count <= 0) {
    //    gi.cprintf(ent, PRINT_HIGH, "Can't drop current weapon\n");
    //    SVG_FreeEdict(dropped);
    //    return;
    //}

    ent->client->pers.inventory[index] -= dropped->count;
    SVG_Inventory_ValidateSelectedItem(ent);
}


/**
*
*
*   Health:
*
*
**/
/**
*   @brief
**/
void MegaHealth_think( svg_item_edict_t *self) {
    if (self->owner->health > self->owner->max_health) {
        self->nextthink = level.time + 1_sec;
        self->owner->health -= 1;
        return;
    }

    if ( !( self->spawnflags & DROPPED_ITEM ) && ( deathmatch->value ) ) {
        SVG_Item_SetRespawn( self, 20 );
    } else {
        SVG_FreeEdict( self );
    }
}
/**
*   @brief
**/
const bool Pickup_Health( svg_item_edict_t *ent, svg_base_edict_t *other ) {
    if ( !( ent->style & HEALTH_IGNORE_MAX ) ) {
        if ( other->health >= other->max_health ) {
            return false;
        }
    }

    other->health += ent->count;

    if (!(ent->style & HEALTH_IGNORE_MAX)) {
        if ( other->health > other->max_health ) {
            other->health = other->max_health;
        }
    }

    if (ent->style & HEALTH_TIMED) {
        ent->SetThinkCallback( MegaHealth_think );
        ent->nextthink = level.time + 5_sec;
        ent->owner = other;
        ent->flags = static_cast<entity_flags_t>( ent->flags | FL_RESPAWN );
        ent->svFlags |= SVF_NOCLIENT;
        ent->solid = SOLID_NOT;
    } else {
        if ( !( ent->spawnflags & DROPPED_ITEM ) && ( deathmatch->value ) ) {
            SVG_Item_SetRespawn( ent, 30 );
        }
    }

    return true;
}

//======================================================================


/**
*   @brief  Precaches all data needed for a given item.
*           This will be called for each item spawned in a level,
*           and for each item in each client's inventory.
**/
void SVG_PrecacheItem( const gitem_t *it)
{
	// WID: C++20: Added const.
    const char *s = nullptr;
	const char *start = nullptr;
    char    data[ MAX_QPATH ] = {};
    int     len;

    if ( !it ) {
        return;
    }

    if ( it->pickup_sound ) {
        gi.soundindex( it->pickup_sound );
    }
    if ( it->world_model ) {
        gi.modelindex( it->world_model );
    }
    if ( it->view_model ) {
        gi.modelindex( it->view_model );
    }
    if ( it->icon ) {
        gi.imageindex( it->icon );
    }

    // parse everything for its ammo
    if ( it->ammo && it->ammo[ 0 ] ) {
        const gitem_t *ammo = SVG_Item_FindByPickupName( it->ammo );
        if ( ammo != it ) {
            SVG_PrecacheItem( ammo );
        }
    }

    // parse the space seperated precache string for other items
    s = it->precaches;
    if ( !s || !s[ 0 ] ) {
        return;
    }

    while (*s) {
        start = s;
        while ( *s && *s != ' ' ) {
            s++;
        }

        len = s - start;
        if ( len >= MAX_QPATH || len < 5 ) {
            gi.error( "SVG_PrecacheItem: item(\"%s\") has unknown extension in precache string: \"%s\"\n", it->classname, data );
        }
        memcpy( data, start, len );
        data[ len ] = 0;
        if ( *s )
            s++;

        // determine type based on extension
        if ( !strcmp( data + len - 4, ".iqm" ) ) {
            gi.modelindex( data );
        } else if ( !strcmp( data + len - 4, ".md2" ) ) {
            gi.modelindex( data );
        } else if ( !strcmp( data + len - 4, ".md3" ) ) {
            gi.modelindex( data );
        } else if ( !strcmp( data + len - 4, ".sp2" ) ) {
            gi.modelindex( data );
        } else if ( !strcmp( data + len - 4, ".wav" ) ) {
            gi.soundindex( data );
        } else if ( !strcmp( data + len - 4, ".pcx" ) ) {
            gi.imageindex( data );
        } else {
            gi.error( "SVG_PrecacheItem: item(\"%s\") has unknown extension in precache string: \"%s\"\n", it->classname, data );
        }
    }

    // Used for sourcing information from precached data.
    if ( it->precached ) {
        it->precached( it );
    }
}

/**
*   @brief  Sets the clipping size and plants the object on the floor.
*
*           Items can't be immediately dropped to floor, because they might
*           be on an entity that hasn't spawned yet.
**/
void SVG_Item_Spawn( svg_item_edict_t *ent, const gitem_t *item ) {
    SVG_PrecacheItem(item);

    #if 0
    // some items will be prevented in deathmatch
    if (deathmatch->value) {
        //if ((int)dmflags->value & DF_NO_ARMOR) {
        //    if ( item->pickup == Pickup_Armor || item->pickup == Pickup_PowerArmor) {
        //        SVG_FreeEdict(ent);
        //        return;
        //    }
        //}
        //if ((int)dmflags->value & DF_NO_ITEMS) {
        //    if (item->pickup == Pickup_Powerup) {
        //        SVG_FreeEdict(ent);
        //        return;
        //    }
        //}
        if ((int)dmflags->value & DF_NO_HEALTH) {
            if (item->pickup == Pickup_Health ) {
                SVG_FreeEdict(ent);
                return;
            }
        }
        if ((int)dmflags->value & DF_INFINITE_AMMO) {
            if ((item->flags == ITEM_FLAG_AMMO) /*|| (strcmp(ent->classname, "weapon_bfg") == 0 )*/) {
                SVG_FreeEdict(ent);
                return;
            }
        }
    }
    #endif // #if 0

    // Don't let them drop items that stay in a coop game.
    //if ((coop->value) && (item->flags & ITEM_FLAG_STAY_COOP)) {
    //    item->drop = NULL;
    //}

    ent->item = item;
    ent->nextthink = level.time + 20_hz;    // items start after other solids
    ent->SetThinkCallback( &svg_item_edict_t::onThink_DropToFloor );
    ent->s.entityFlags = item->world_model_flags;
    ent->s.renderfx = RF_GLOW;
    ent->s.entityType = ET_ITEM;
    if ( ent->model ) {
        gi.modelindex( ent->model );
    }
}

/**
* 
* 
*   Item List:
*   Defined in sharedgame/sg_items.cpp as sg_ItemList[].
*   ServerGame hooks up callbacks and info pointers in SVG_InitItems().
* 
* 
**/


// <Q2RTXP>: WID: TODO: Implement as separate entties.
#if 0
/**
*   @brief  item_health (.3 .3 1) ( -16 - 16 - 16 ) ( 16 16 16 )
**/
void SP_item_health(svg_base_edict_t *self)
{
    if (deathmatch->value && ((int)dmflags->value & DF_NO_HEALTH)) {
        SVG_FreeEdict(self);
        return;
    }

    self->model = "models/items/healing/medium/tris.md2";
    self->count = 10;
    SVG_Item_Spawn(self, SVG_Item_FindByPickupName("Health"));
    gi.soundindex("items/n_health.wav");
}

/**
*   @brief  item_health_small (.3 .3 1) ( -16 - 16 - 16 ) ( 16 16 16 )
**/
void SP_item_health_small(svg_base_edict_t *self)
{
    if (deathmatch->value && ((int)dmflags->value & DF_NO_HEALTH)) {
        SVG_FreeEdict(self);
        return;
    }

    self->model = "models/items/healing/stimpack/tris.md2";
    self->count = 2;
    SVG_Item_Spawn(self, SVG_Item_FindByPickupName("Health"));
    self->style = HEALTH_IGNORE_MAX;
    gi.soundindex("items/s_health.wav");
}

/**
*   @brief  item_health_large (.3 .3 1) ( -16 - 16 - 16 ) ( 16 16 16 )
**/
void SP_item_health_large(svg_base_edict_t *self)
{
    if (deathmatch->value && ((int)dmflags->value & DF_NO_HEALTH)) {
        SVG_FreeEdict(self);
        return;
    }

    self->model = "models/items/healing/large/tris.md2";
    self->count = 25;
    SVG_Item_Spawn(self, SVG_Item_FindByPickupName("Health"));
    gi.soundindex("items/l_health.wav");
}

/**
*   @brief  item_health_mega (.3 .3 1) ( -16 - 16 - 16 ) ( 16 16 16 )
**/
void SP_item_health_mega(svg_base_edict_t *self)
{
    if (deathmatch->value && ((int)dmflags->value & DF_NO_HEALTH)) {
        SVG_FreeEdict(self);
        return;
    }

    self->model = "models/items/mega_h/tris.md2";
    self->count = 100;
    SVG_Item_Spawn(self, SVG_Item_FindByPickupName("Health"));
    gi.soundindex("items/m_health.wav");
    self->style = HEALTH_IGNORE_MAX | HEALTH_TIMED;
}
#endif // #if 0

/**
*	@brief	Initialize server items list and bind server callbacks.
**/
void SVG_InitItems( void ) {
	/**
	*	Initialize item count from shared master list.
	**/
	// Assign total item count from shared master list.
	game.num_items = num_sg_ItemList;

	/**
	*	Bind ServerGame specific callbacks and info pointers onto sg_ItemList.
	**/
	// Iterate through all items in the shared master list.
	for ( int32_t i = 0; i < num_sg_ItemList; i++ ) {
		// Acquire pointer to the current item entry.
		sg_item_t *it = &sg_ItemList[ i ];

		// Skip empty or unassigned item entries.
		if ( !it->classname ) {
			continue;
		}

		// Weapon: Fists.
		if ( !Q_stricmp( it->classname, "weapon_fists" ) ) {
			it->precached = Weapon_Fists_Precached;
			it->pickup = SVG_Player_Weapon_Pickup;
			it->use = SVG_Player_Weapon_Use;
			it->drop = SVG_Player_Weapon_Drop;
			it->weaponthink = Weapon_Fists;
			it->info = &fistsItemInfo;
		}
		// Weapon: Pistol(Glock 19)
		else if ( !Q_stricmp( it->classname, "weapon_pistol_glock19" ) ) {
			it->precached = Weapon_Pistol_Glock19_Precached;
			it->pickup = SVG_Player_Weapon_Pickup;
			it->use = SVG_Player_Weapon_Use;
			it->drop = SVG_Player_Weapon_Drop;
			it->weaponthink = Weapon_Pistol_Glock19;
			it->info = &pistolGlock19ItemInfo;
		}
		// Weapon: Beretta 92.
		else if ( !Q_stricmp( it->classname, "weapon_pistol_beretta92" ) ) {
			it->precached = Weapon_Pistol_Beretta92_Precached;
			it->pickup = SVG_Player_Weapon_Pickup;
			it->use = SVG_Player_Weapon_Use;
			it->drop = SVG_Player_Weapon_Drop;
			it->weaponthink = Weapon_Pistol_Beretta92;
			it->info = &pistolBeretta92ItemInfo;
		}
		// Ammo items.
		else if ( ( it->flags & ITEM_FLAG_AMMO ) != 0 ) {
			it->pickup = Pickup_Ammo;
			it->drop = Drop_Ammo;
		}
		// Health items.
		else if ( it->pickup_name && !Q_stricmp( it->pickup_name, "Health" ) ) {
			it->pickup = Pickup_Health;
		}
	}
}



/*
===============
SVG_SetItemNames

Called by worldspawn
===============
*/
void SVG_SetItemNames(void) {
    for ( int32_t i = 0 ; i < game.num_items; i++ ) {
        gitem_t *it = &itemlist[i];
        gi.configstring(CS_ITEMS + i, it->pickup_name);
    }

    //jacket_armor_index = ITEM_INDEX(SVG_Item_FindByPickupName("Jacket Armor"));
    //combat_armor_index = ITEM_INDEX(SVG_Item_FindByPickupName("Combat Armor"));
    //body_armor_index   = ITEM_INDEX(SVG_Item_FindByPickupName("Body Armor"));
    //power_screen_index = ITEM_INDEX(SVG_Item_FindByPickupName("Power Screen"));
    //power_shield_index = ITEM_INDEX(SVG_Item_FindByPickupName("Power Shield"));
}

/**
*	@brief	Set crowdID skin for used by crowd system.
**/
void SVG_RegisterCrowdIDSkins( void ) {
	// Delegate crowd skin texture registration to the testdummy debug entity class.
	svg_monster_testdummy_debug_t::RegisterCrowdIDSkins();
}