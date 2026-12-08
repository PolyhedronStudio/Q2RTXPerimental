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
// g_weapon.c

#include "svgame/svg_local.h"
#include "svgame/svg_entity_events.h"
#include "svgame/svg_utils.h"
#include "svgame/svg_weapons.h"
#include "svgame/entities/svg_item_edict.h"
#include "svgame/player/svg_player_client.h"

#include "sharedgame/sg_misc.h"
#include "sharedgame/pmove/sg_pmove.h"


static bool     is_quad;
static byte     is_silenced;

/**
*
* 
*	'Sound' entity thinking routine. The sound entity will be active and reachable by the SVG_Entity_IsVisible
*	method for a specific amount of time, after which it'll free itself again. If we do not, we'd be having a
*	continuous allocating of edicts. We don't want that.
* 
* 
**/
//! The lifetime of the sound entity, after which it'll free itself again. If we do not, we'd be having a continuous allocating of edicts. We don't want that.
static constexpr QMTime SoundEntityLifetime = 24_sec;

DECLARE_GLOBAL_CALLBACK_THINK( PlayerNoise_onThink );
//! Implementation of the sound entity thinking routine. The sound entity will be active and reachable by the SVG_Entity_IsVisible method for a specific amount of time, after which it'll free itself again. If we do not, we'd be having a continuous allocating of edicts. We don't want that.
DEFINE_GLOBAL_CALLBACK_THINK( PlayerNoise_onThink )( svg_base_edict_t *self ) -> void {
	// Unlink and disable the sound entity if its lifetime has expired.
	gi.unlinkentity( self );
	// Not in-use anymore.
	self->inUse = false;
	// Escape.


	//// The lifetime of this sound entity.
	//if ( self->last_sound_time < level.time - 6_sec ) {
	//	// Unlink.
	//	gi.unlinkentity( self );
	//	// Not in-use anymore.
	//	self->inUse = false;
	//	// Escape.
	//	return;
	//}

	//// Set think method for the next frame.
	self->nextthink = level.time + FRAME_TIME_MS;
	self->SetThinkCallback( &SVG_FreeEdict );
}

/**
*	Function to inspect whether a noise entity is valid for sighting purposes. 
*	Checks if the noise entity is still within its lifetime, and if not, 
*	unlinks it and marks it as not in-use.
**/
const bool SVG_PlayerNoise_IsEntityAlive( svg_base_edict_t *noise ) {
	// Check if the noise entity is active.
	if ( !SVG_Entity_IsActive( noise ) ) {
		// Not valid.
		return false;
	}
	// Check if the noise entity is still within its lifetime.
	if ( noise->last_sound_time < level.time - SoundEntityLifetime ) {
		// Unlink.
		gi.unlinkentity( noise );
		// Not in-use anymore.
		noise->inUse = false;
		// Not alife anymore.
		return false;
	}
	// Alive and kicking..
	return true;
}

/**
*	Small utility function to setup the player noise entity for a player. 
**/
static inline void PlayerNoise_Setup( svg_base_edict_t *noise, svg_base_edict_t *who, const int32_t soundType ) {

	if ( soundType == PLAYER_NOISE_WEAPON ) {
		noise->s.entityType = ET_PLAYER_NOISE_WEAPON;
	} else if ( soundType == PLAYER_NOISE_IMPACT ) {
		noise->s.entityType = ET_PLAYER_NOISE_IMPACT;
	} else if ( soundType == PLAYER_NOISE_SELF ) {
		noise->s.entityType = ET_PLAYER_NOISE_PERSONAL;
	}
	//noise->solid = SOLID_TRIGGER;
	noise->mins = { -8, -8, -8 };
	noise->maxs = { -8, -8, -8 };
	noise->owner = who;
	noise->svFlags = SVF_NOCLIENT;
	noise->nextthink = level.time + SoundEntityLifetime;
	noise->SetThinkCallback( PlayerNoise_onThink );
	//gi.linkentity( noise );
}

/**
*   @detail Each NPC entity can have three noise objects associated with it:
*           - An entity indicating a client's own personal noise (jumping, pain, weapon firing)
*			- A weapon target noise (weapon firing)
*           - A target noise (bullet wall impacts)
*
*           Monsters that don't directly see the player can move to a noise in hopes of seeing the player from there.
**/
void SVG_PlayerNoise_MakeNoise( svg_base_edict_t *who, const Vector3 &where, int type ) {
	// <Q2RTXP>: TODO: Just move into a game rule check function.
	//if ( deathmatch->value ) {
	//	return;
	//}

	// If the client has the FL_NOTARGET flag, then we don't want to create noise entities for them, 
	// because the monsters won't be able to see them anyway, so it would just be a waste of resources.
	if ( who->flags & FL_NOTARGET ) {
		return;
	}

	// If the player doesn't have noise entities, create them.
	svg_base_edict_t *personalNoise = who->personalNoiseEntity;
	if ( personalNoise == nullptr ) {
		// Personal noise entity:
		personalNoise = g_edict_pool.AllocateNextFreeEdict<svg_base_edict_t>( "player_noise" );
		// Setup the noise entity:
		PlayerNoise_Setup( personalNoise, who, PLAYER_NOISE_SELF );
		// Assign the personal noise entity to the player.
		who->personalNoiseEntity = personalNoise;
	}
	svg_base_edict_t *weaponNoise = who->weaponNoiseEntity;
	if ( weaponNoise == nullptr ) {
		// Weapon target noise entity:
        weaponNoise = g_edict_pool.AllocateNextFreeEdict<svg_base_edict_t>( "player_noise" );
		// Setup the noise entity:
		PlayerNoise_Setup( weaponNoise, who, PLAYER_NOISE_WEAPON );
		// Assign the weapon noise entity to the player.
		who->weaponNoiseEntity = weaponNoise;
    }
	// Impact noise entity:
	svg_base_edict_t *impactNoise = who->impactNoiseEntity;
	if ( impactNoise == nullptr ) {
		// Weapon target noise entity:
		impactNoise = g_edict_pool.AllocateNextFreeEdict<svg_base_edict_t>( "player_noise" );
		// Setup the noise entity:
		PlayerNoise_Setup( impactNoise, who, PLAYER_NOISE_IMPACT );
		// Assign the weapon noise entity to the player.
		who->impactNoiseEntity = impactNoise;
	}

	#if 1 // <Q2RTXP>: WID: For testing purposes we use the impact noise first above all noise types, 
		  // so we can easily visualize monster path movement. 
		  // We can remove this later when we're sure everything is working fine.
	// Weapon noises are prioritized over impact noises, which are prioritized over personal noises. 
	// This is because weapon noises are more important for monsters to react to, 
	// and impact noises are more important than personal noises.
	svg_base_edict_t *noise = nullptr;
	if ( type == PLAYER_NOISE_IMPACT ) {
		noise = who->impactNoiseEntity;
		if ( noise ) {
			noise->inUse = true; // <Q2RTXP>: TODO: Hmmm... This should happen at loadlevel time.
			noise->last_sound_time = level.time;
		}
		level.impact_sound_entity = noise;
		level.impact_sound_entity_time = level.time;
	} else if ( type == PLAYER_NOISE_WEAPON ) {
		noise = who->weaponNoiseEntity;
		if ( noise ) {
			noise->inUse = true; // <Q2RTXP>: TODO: Hmmm... This should happen at loadlevel time.
			noise->last_sound_time = level.time;
		}
		level.weapon_sound_entity = noise;
		level.weapon_sound_entity_time = level.time;
	} else if ( type == PLAYER_NOISE_SELF ) {
		noise = who->personalNoiseEntity;
		if ( noise ) {
			noise->inUse = true; // <Q2RTXP>: TODO: Hmmm... This should happen at loadlevel time.
			noise->last_sound_time = level.time;
		}
		level.personal_sound_entity = noise;
		level.personal_sound_entity_time = level.time;
	}
	#else
	// Weapon noises are prioritized over impact noises, which are prioritized over personal noises. 
	// This is because weapon noises are more important for monsters to react to, 
	// and impact noises are more important than personal noises.
	svg_base_edict_t *noise = nullptr;
	if ( type == PLAYER_NOISE_WEAPON ) {
		noise = who->weaponNoiseEntity;
		if ( noise ) {
			noise->inUse = true; // <Q2RTXP>: TODO: Hmmm... This should happen at loadlevel time.
			noise->last_sound_time = level.time;
		}
		level.weapon_sound_entity = noise;
		level.weapon_sound_entity_time = level.time;
	} else if ( type == PLAYER_NOISE_IMPACT ) {
		noise = who->impactNoiseEntity;
		if ( noise ) {
			noise->inUse = true; // <Q2RTXP>: TODO: Hmmm... This should happen at loadlevel time.
			noise->last_sound_time = level.time;
		}
		level.impact_sound_entity = noise;
		level.impact_sound_entity_time = level.time;
    } else if ( type == PLAYER_NOISE_SELF ) {
		noise = who->personalNoiseEntity;
		if ( noise ) {
			noise->inUse = true; // <Q2RTXP>: TODO: Hmmm... This should happen at loadlevel time.
			noise->last_sound_time = level.time;
		}
		level.personal_sound_entity = noise;
		level.personal_sound_entity_time = level.time;
    }
	#endif
	if ( noise != nullptr ) {
		// Add a small offset for the Z axis so it won't trip out path finding.
		Vector3 whereOffsetOrigin = where;
		#if 1
		// Find the normal to use for offsetting the origin by.
		Vector3 offsetAngleNormal = QM_Vector3Normalize( where - who->currentOrigin );
		// Add it.
		whereOffsetOrigin += -offsetAngleNormal * 0.3125;
		//gi.dprintf( "Noise origin offset by %f units in direction of %f %f %f\n", 0.3125, offsetAngleNormal.x, offsetAngleNormal.y, offsetAngleNormal.z );
		#endif
		// Set origin and absMaxs.
		SVG_Util_SetEntityOrigin( noise, whereOffsetOrigin, true );//VectorCopy( where, noise->s.origin );
		//gi.dprintf( "Noise entity origin set to %f %f %f\n", noise->s.origin[ 0 ], noise->s.origin[ 1 ], noise->s.origin[ 2 ] );
		VectorSubtract( whereOffsetOrigin, noise->maxs, noise->absMin );
		VectorAdd( whereOffsetOrigin, noise->maxs, noise->absMax );

		noise->last_sound_time = level.time;
		gi.linkentity( noise );
	}
}

/** 
*   @brief  Called when a weapon item has been touched.
**/
const bool SVG_Player_Weapon_Pickup( svg_item_edict_t *ent, svg_base_edict_t *other ) {
    int         index;

    // Get the item index.
    index = ITEM_INDEX(ent->item);

    // Leave the weapon for others to pickup if we already got one.
    if ((((int)(dmflags->value) & DF_WEAPONS_STAY) || coop->value)
        && other->client->pers.inventory[index]) {
        if (!(ent->spawnflags & (DROPPED_ITEM | DROPPED_PLAYER_ITEM)))
            return false;   // leave the weapon for others to pickup
    }

    // Increment item count.
    other->client->pers.inventory[index]++;

	// Initialize weapon clip ammo if empty.
	if ( ent->item && ent->item->weapon_index > 0 && ent->item->weapon_index < MAX_ITEMS ) {
		if ( other->client->pers.weapon_clip_ammo[ ent->item->weapon_index ] <= 0 ) {
			other->client->pers.weapon_clip_ammo[ ent->item->weapon_index ] = ent->item->clip_capacity;
		}
	}

    if (!(ent->spawnflags & DROPPED_ITEM)) {
        // Pointer to ammo type.
        const gitem_t *ammo;
        // give them some ammo with it
        ammo = SVG_Item_FindByPickupName(ent->item->ammo);
        if ( (int)dmflags->value & DF_INFINITE_AMMO ) {
            SVG_ItemAmmo_Add( other, ammo, 1000 );
        } else {
            SVG_ItemAmmo_Add( other, ammo, ammo->quantity );
        }

        // If weapon wasn't dropped by a player.
        if ( !( ent->spawnflags & DROPPED_PLAYER_ITEM ) ) {
            // Deathmatch Path:
            if ( deathmatch->value ) {
                // Apply item entity FL_RESPAWN flag immediately.
                if ( (int)( dmflags->value ) & DF_WEAPONS_STAY ) {
                    ent->flags = static_cast<entity_flags_t>( ent->flags | FL_RESPAWN );
                // Set a duration for respawning:
                } else {
                    SVG_Item_SetRespawn( ent, 30 );
                }
            }
            // Coop Path:
            if ( coop->value ) {
                // Apply item entity FL_RESPAWN flag.
                ent->flags = static_cast<entity_flags_t>( ent->flags | FL_RESPAWN );
            }
        }
    }

    // Set item as the new weapon to switch to.
    if ( other->client->pers.weapon != ent->item &&
        ( other->client->pers.inventory[ index ] == 1 ) &&
        ( !deathmatch->value || other->client->pers.weapon == SVG_Item_FindByClassName( "weapon_pistol_glock19" ) ) ) {
        other->client->newweapon = ent->item;
    }

    return true;
}



/**
*	@brief	Called when the 'Old Weapon' has been dropped all the way. This function will
*			make the 'newweapon' as the client's current weapon.
*	@param	ent		Entity (player client) performing the weapon change.
**/
void SVG_Player_Weapon_Change( svg_base_edict_t *ent ) {
	/**
	*	Sanity check: ensure entity and client state are valid.
	**/
	if ( !ent || !ent->client ) {
		return;
	}

	int32_t i = 0;

	/**
	*	If the player currently has no active weapon (e.g. initial spawn or cleared state),
	*	skip holstering and switch directly to the new weapon.
	**/
	if ( !ent->client->pers.weapon ) {
		goto allowchange;
	}

	{
		// Check whether the current weapon mode can be interrupted to begin holstering.
		const bool canChangeMode = ( ent->client->weaponState.canChangeMode
			|| ent->client->weaponState.mode == WEAPON_MODE_IDLE
			|| ent->client->weaponState.mode == WEAPON_MODE_AIM_IDLE );
		// Check if currently in holstering mode.
		const bool isHolsterMode = ( ent->client->weaponState.mode == WEAPON_MODE_HOLSTERING );
		// Check if the holster animation has reached or passed its end time.
		const bool isAnimationFinished = ( ent->client->weaponState.animation.currentTime >= ent->client->weaponState.animation.endTime
			|| level.time >= ent->client->weaponState.animation.endTime );

		/**
		*	If changing to a different weapon, holster the current weapon first.
		**/
		if ( ent->client->pers.weapon != ent->client->newweapon ) {
			// Engage into holster mode if we are allowed to change mode and not already holstering.
			if ( canChangeMode && !isHolsterMode ) {
				// Clear any active zoom/aim state before holstering.
				if ( ent->client->weaponState.mode >= WEAPON_MODE_AIM_IN || ent->client->weaponState.aimState.isAiming ) {
					ent->client->weaponState.aimState = {};
					SVG_Player_ResetPlayerStateFOV( ent->client );
				}

				// Engage weapon holstering mode.
				SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_HOLSTERING, (const weapon_mode_animation_t *)ent->client->pers.weapon->info, true );

				// Fire holster/draw event for the client.
				SVG_EntityEvent_ClientWeaponHolsterAndDraw( ent );
				return;
			}

			// Complete the switch once the holstering animation has finished.
			if ( isHolsterMode && isAnimationFinished ) {
				// Allow the change to take place.
				goto allowchange;
			} else {
				// Still holstering or waiting for current action to finish.
				return;
			}
		}
	}

allowchange:
	// Store current weapon as last weapon.
	ent->client->pers.lastweapon = ent->client->pers.weapon;
	// Make the new weapon the current one.
	ent->client->pers.weapon = ent->client->newweapon;
	// Clear out the newweapon pointer. (We have made the switch now.)
	ent->client->newweapon = nullptr;

	/**
	*	Set visible weapon model.
	**/
	if ( ent->s.modelindex == MODELINDEX_PLAYER ) {
		// Encode client number and weapon index into skinnum.
		if ( ent->client->pers.weapon ) {
			i = ( ent->client->pers.weapon->weapon_index & 0xff );
		} else {
			i = 0;
		}
		// First decode existing skinnum.
		encoded_skinnum_t skinnum = static_cast<encoded_skinnum_t>( ent->s.skinnum );
		// Now set the values.
		skinnum.clientNumber = static_cast<int16_t>( ent->client->clientNum );
		skinnum.viewWeaponIndex = static_cast<uint8_t>( i );
		// Re-encode skinnum.
		ent->s.skinnum = skinnum.skinnum;
	}

    /**
	*	Find the appropriate matching ammo index.
	**/
    if ( ent->client->pers.weapon && ent->client->pers.weapon->ammo ) {
        ent->client->ammo_index = ITEM_INDEX( SVG_Item_FindByPickupName( ent->client->pers.weapon->ammo ) );
    } else {
        ent->client->ammo_index = 0;
    }

	/**
	*	Unset player gun model and animationIDs if no weapon is present.
	**/
    if ( !ent->client->pers.weapon ) {
        // dead
        ent->client->ps.gun.modelIndex = 0;
        ent->client->ps.gun.animationID = 0;
        return;
    }
    /**
	* Otherwise, now switch the actual model up for the player state.
	**/
    ent->client->ps.gun.modelIndex = gi.modelindex( ent->client->pers.weapon->view_model );

    // Engage into "Drawing" weapon mode.
    SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_DRAWING, (const weapon_mode_animation_t*)ent->client->pers.weapon->info, true );
    
	// Fire an actual event for the client at hand.
    // <Q2RTXP>: TODO: Implement draw specific animation and holster specific instead.
    //SG_PlayerState_AddPredictableEvent( PS_EV_WEAPON_DRAW, 0, &ent->client->ps );
    //SG_PlayerState_AddPredictableEvent( PS_EV_WEAPON_HOLSTER_AND_DRAW, 0, &ent->client->ps );
	
	//SVG_EntityEvent_ClientWeaponDraw( ent );
	//SVG_EntityEvent_ClientWeaponHolsterAndDraw( ent );

    // Adjust player client animation.
    //gi.dprintf( "%s: WID: TODO: Implement weapon draw player animation here\n", __func__ );
 //   ent->client->anim_priority = ANIM_PAIN;
 //   if (ent->client->ps.pmove.pm_flags & PMF_DUCKED) {
 //       ent->s.frame = FRAME_crpain1;
 //       ent->client->anim_end = FRAME_crpain4;
 //   } else {
 //       ent->s.frame = FRAME_pain301;
 //       ent->client->anim_end = FRAME_pain304;
 //   }
	//ent->client->anim_time = 0_ms;
}

/**
*   @brief  Callback for when a weapon change is enforced to occure due to having ran out of ammo.
**/
//static void P_NoAmmoWeaponChange( svg_base_edict_t *ent, bool sound = false ) {
//	if ( sound ) {
//		if ( level.time >= ent->client->empty_weapon_click_sound ) {
//			gi.sound( ent, CHAN_VOICE, gi.soundindex( "weapons/noammo.wav" ), 1, ATTN_NORM, 0 );
//			ent->client->empty_weapon_click_sound = level.time + 1_sec;
//		}
//	}
//
//    // Find the next best weapon to utilize.
//    //if (ent->client->pers.inventory[ITEM_INDEX(SVG_Item_FindByPickupName("bullets"))]
//    //    &&  ent->client->pers.inventory[ITEM_INDEX(SVG_Item_FindByPickupName("machinegun"))]) {
//    //    ent->client->newweapon = SVG_Item_FindByPickupName("machinegun");
//    //    return;
//    //}
//    //if (ent->client->pers.inventory[ITEM_INDEX(SVG_Item_FindByPickupName("shells"))] > 1
//    //    &&  ent->client->pers.inventory[ITEM_INDEX(SVG_Item_FindByPickupName("super shotgun"))]) {
//    //    ent->client->newweapon = SVG_Item_FindByPickupName("super shotgun");
//    //    return;
//    //}
//    //if (ent->client->pers.inventory[ITEM_INDEX(SVG_Item_FindByPickupName("shells"))]
//    //    &&  ent->client->pers.inventory[ITEM_INDEX(SVG_Item_FindByPickupName("shotgun"))]) {
//    //    ent->client->newweapon = SVG_Item_FindByPickupName("shotgun");
//    //    return;
//    //}
//    
//    // We got no other weapons yet.
//    ent->client->newweapon = SVG_Item_FindByPickupName( "fists" );
//}



/**
*	@brief	Prepares a switch to the newly requested weapon item.
*	@param	ent		Entity (player client) requesting the weapon change.
*	@param	item	Item descriptor pointer of the weapon to equip.
*	@note	Validates ammo availability across current clip and inventory reserve.
**/
void SVG_Player_Weapon_Use( svg_base_edict_t *ent, const gitem_t *item ) {
	/**
	*	Sanity checks: ensure entity, client state, and weapon item pointer are valid.
	**/
	if ( !ent || !ent->client || !item ) {
		return;
	}

	/**
	*	Check if player is already using this weapon.
	**/
	// If already using this weapon and not currently changing away from it, nothing to do.
	if ( item == ent->client->pers.weapon && ( !ent->client->newweapon || ent->client->newweapon == item ) ) {
		return;
	}
	// If player was in the process of changing away, but re-selects the active weapon, cancel pending switch.
	if ( item == ent->client->pers.weapon && ent->client->newweapon != nullptr ) {
		ent->client->newweapon = nullptr;
		// If we had already started holstering the current weapon, draw it back up instead of remaining stuck holstered.
		if ( ent->client->weaponState.mode == WEAPON_MODE_HOLSTERING && ent->client->pers.weapon->info ) {
			SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_DRAWING, (const weapon_mode_animation_t *)ent->client->pers.weapon->info, true );
		}
		return;
	}

	/**
	*	Check ammo availability if this weapon consumes ammo and empty selection is disabled.
	**/
	int32_t ammo_index = 0;
	const gitem_t *ammo_item = nullptr;
	if ( item->ammo && item->ammo[ 0 ] != '\0' && !g_select_empty->value && !( item->flags & ITEM_FLAG_AMMO ) ) {
		ammo_item = SVG_Item_FindByPickupName( item->ammo );
		ammo_index = ammo_item ? ITEM_INDEX( ammo_item ) : 0;

		// Fetch weapon clip ammo and reserve inventory ammo.
		const int32_t clipAmmo = ( item->weapon_index > 0 && item->weapon_index < MAX_ITEMS )
			? ent->client->pers.weapon_clip_ammo[ item->weapon_index ] : 0;
		const int32_t reserveAmmo = ( ammo_index > 0 && ammo_index < MAX_ITEMS )
			? ent->client->pers.inventory[ ammo_index ] : 0;

		// If out of both clip ammo and reserve ammo, reject weapon switch.
		if ( clipAmmo <= 0 && reserveAmmo <= 0 ) {
			gi.cprintf( ent, PRINT_HIGH, "No %s for %s.\n", ammo_item ? ammo_item->pickup_name : "ammo", item->pickup_name );
			return;
		}
	}

	/**
	*	Engage weapon change: assign newweapon so weapon think initiates holster and draw.
	**/
	if ( item->info ) {
		// Change to this weapon when current weapon finishes holstering.
		ent->client->newweapon = item;
	}
}
/**
*   @brief  Called if the weapon item is wanted to be dropped by the player.
**/
void SVG_Player_Weapon_Drop( svg_base_edict_t *ent, const gitem_t *item ) {
    int     index;

    // Don't allow dropping in WEAPONS_STAY Deathmatch mode.
    if ( (int)( dmflags->value ) & DF_WEAPONS_STAY ) {
        return;
    }

    // Get item index.
    index = ITEM_INDEX( item );

    // See if we're already using it (it is an active weapon), if we are, exit.
    if ( ( ( item == ent->client->pers.weapon ) || ( item == ent->client->newweapon ) ) && ( ent->client->pers.inventory[ index ] == 1 ) ) {
        gi.cprintf( ent, PRINT_HIGH, "Can't drop current weapon\n" );
        return;
    }

    // Drop the item.
    Drop_Item( ent, item );
    // Decrement item inventory count.
    ent->client->pers.inventory[ index ]--;
}



/**
*
*
*	Weapon Target Projecting:
*
*
**/
/**
*   @brief  Wraps up the new more modern SVG_Player_ProjectDistance.
**/
void SVG_Player_ProjectDistance( svg_base_edict_t *ent, vec3_t point, vec3_t distance, vec3_t forward, vec3_t right, vec3_t result ) {
    // Adjust distance to handedness.
    Vector3 _distance = distance;
    if ( ent->client->pers.hand == LEFT_HANDED ) {
        _distance[ 1 ] *= -1;
    } else if ( ent->client->pers.hand == CENTER_HANDED ) {
        _distance[ 1 ] = 0;
    }
    const Vector3 _result = SVG_Util_ProjectSource( point, _distance, forward, right );
    // Copy the resulting values into the result vec3_t array(ptr).
    VectorCopy( _result, result );
}
/**
*   @brief  Project the 'ray of fire' from the source to its (source + dir * distance) target.
**/
const Vector3 SVG_Player_ProjectDistance( svg_base_edict_t *ent, const Vector3 &point, const Vector3 &distance, const Vector3 &forward, const Vector3 &right ) {
    // Adjust distance to handedness.
    Vector3 _distance = distance;
    if ( ent->client->pers.hand == LEFT_HANDED ) {
        _distance[ 1 ] *= -1;
    } else if ( ent->client->pers.hand == CENTER_HANDED ) {
        _distance[ 1 ] = 0;
    }

    return SVG_Util_ProjectSource( point, _distance, forward, right );

    // Aim fix from Yamagi Quake 2.
    // Now the projectile hits exactly where the scope is pointing.
    //if ( aimfix->value ) {
    //    vec3_t start, end;
    //    VectorSet( start, ent->s.origin[ 0 ], ent->s.origin[ 1 ], ent->s.origin[ 2 ] + (float)ent->viewheight );
    //    VectorMA( start, CM_MAX_WORLD_SIZE, forward, end );

    //    svg_trace_t	tr = SVG_Trace( start, NULL, NULL, end, ent, CM_CONTENTMASK_SHOT );
    //    if ( tr.fraction < 1 ) {
    //        VectorSubtract( tr.endpos, result, forward );
    //        VectorNormalize( forward );
    //    }
    //}
}
/**
*   @brief  Project the 'ray of fire' from the source, and then target the crosshair/scope's center screen
*           point as the final destination.
*   @note   The forward vector is normalized.
**/
void SVG_Player_ProjectSource( svg_base_edict_t *ent, const vec3_t point, const vec3_t distance, vec3_t forward, vec3_t right, vec3_t result ) {
    // Adjust distance to handedness.
    Vector3 _distance = distance;
    if ( ent->client->pers.hand == LEFT_HANDED ) {
        _distance[ 1 ] *= -1;
    } else if ( ent->client->pers.hand == CENTER_HANDED ) {
        _distance[ 1 ] = 0;
    }
    SVG_Util_ProjectSource( point, &_distance.x, forward, right, result );

    // Aim fix from Yamagi Quake 2.
    // Now the projectile hits exactly where the scope is pointing.
    const Vector3 start = { ent->s.origin[ 0 ], ent->s.origin[ 1 ], ent->s.origin[ 2 ] + (float)ent->viewheight };
    const Vector3 end = QM_Vector3MultiplyAdd( start, CM_MAX_WORLD_SIZE, forward );
    svg_trace_t	tr = SVG_Trace( &start.x, qm_vector3_null, qm_vector3_null, &end.x, ent, CM_CONTENTMASK_SHOT );
    if ( tr.fraction < 1 ) {
        VectorSubtract( tr.endpos, result, forward );
        VectorNormalize( forward );
    }
}
/**
*   @brief  Wraps up the new more modern SVG_Player_ProjectSource.
**/
const Vector3 SVG_Player_ProjectSource( svg_base_edict_t *ent, const Vector3 &point, const Vector3 &distance, Vector3 &forward, Vector3 &right ) {
    Vector3 result = {};
    SVG_Player_ProjectSource( ent, &point.x, &distance.x, &forward.x, &right.x, &result.x );
    return result;
}

/**
*
*
*	Core Weapon Mechanics:
* 
* 
**/
/**
*   @brief  Acts as a sub method for cleaner code, used by weapon item animation data precaching.
**/
void SVG_Player_Weapon_SetModeAnimationFromSKM( weapon_item_info_t *itemInfo, const skm_anim_t *skmAnim, const int32_t modeID, const int32_t skmAnimationID ) {
    // Ensure ItemInfo is valid:
    if ( !itemInfo ) {
        gi.dprintf( "%s: itemInfo == nullptr!\n", __func__ );
        return;
    }
    // Ensure SKM is valid.
    if ( !skmAnim ) {
        gi.dprintf( "%s: skmAnim == nullptr!\n", __func__ );
        return;
    }
    // Ensure modeID is valid.
    if ( modeID < 0 || modeID >= WEAPON_MODE_MAX ) {
        gi.dprintf( "%s: modeID(#%i) < 0 or >= WEAPON_MODE_MAX\n", __func__, modeID );
        return;
    }

    // Get mode based animations array.
    weapon_mode_animation_t *modeAnimations = itemInfo->modeAnimations;
    // Get animation for modeID.
    weapon_mode_animation_t *modeAnimation = &modeAnimations[ modeID ];

    // Start filling the specified modeID slot with the iqmAnim data.
    modeAnimation->modelAnimationID = skmAnimationID;
    modeAnimation->startFrame = skmAnim->first_frame;
    modeAnimation->endFrame = skmAnim->first_frame + skmAnim->num_frames;
    modeAnimation->duration = QMTime::FromMilliseconds( BASE_FRAMETIME ) * skmAnim->num_frames;
}
/**
*   @brief  Will iterate the model animations, assigning animationIDs for the matching queried weapon mode its animation names.
*   @note   modeAnimations and modeAnimationNames are expected to be of size WEAPON_MODE_MAX!!
*   @return True if all animation names were matched and precached with the SKM data.
**/
const bool SVG_Player_Weapon_PrecacheItemInfo( weapon_item_info_t *weaponItemInfo, const std::string &weaponName, const std::string &weaponViewModel ) {
    // Ensure ItemInfo is valid:
    if ( !weaponItemInfo ) {
        gi.dprintf( "%s: weaponItemInfo == nullptr!\n", __func__ );
        return false;
    }
    // Get the model we want the animation data from.
    const model_t *weaponViewModelData = gi.GetModelDataForName( weaponViewModel.c_str() );
    if ( !weaponViewModelData ) {
        gi.dprintf( "%s: No viewmodel found. Failed to precache '%s' weapon animation data for item->view_model(%s)\n", __func__, weaponName.c_str(), weaponViewModel.c_str() );
        return false;
    }
    // Validate the IQM data.
    if ( !weaponViewModelData->skmData ) {
        gi.dprintf( "%s: No SKMData found. Failed to precache '%s' weapon animation data for item->view_model(%s)\n", __func__, weaponName.c_str(), weaponViewModel.c_str());
        return false;
    }
    // Get mode based animations array.
    weapon_mode_animation_t *modeAnimations = weaponItemInfo->modeAnimations;

    // We can safely operate now, get our skeletal model data pointer.
    const skm_model_t *skmData = weaponViewModelData->skmData;
    // For warning if we did not find animations for all modes.
    bool foundAll = true;
    // Cover all our modes. If we can't find a matching animation name, default to 0, which tends to be the idle animation.
    for ( int32_t modeID = 0; modeID < WEAPON_MODE_MAX; modeID++ ) {
        const char *animationName = modeAnimations[ modeID ].skmAnimationName;
        // We skip over animations that are left out, meaning they aren't used.
        if ( animationName == nullptr || strlen( animationName ) == 0 ) {
            continue;
        }

        // First Skeletal Model(Referred to as SKM) animation.
        const skm_anim_t *skmAnim = &skmData->animations[ 0 ];
        // For warning
        bool foundAnimation = false;
        // Iterate through all its animations, acquiring those we need for our 'Weapon Modes'.
        for ( int32_t animID = 0; animID < skmData->num_animations; animID++, skmAnim++ ) {
            // Animation name matches that found in our mode name list.
            if ( !strcmp( skmAnim->name, animationName ) ) {
                // Set the the queried for and found animation data for this weapon mode.
                SVG_Player_Weapon_SetModeAnimationFromSKM( weaponItemInfo, skmAnim, modeID, animID );
                // We found animation.
                foundAnimation = true;
            } else {
                continue;
            }
        }

        if ( !foundAnimation ) {
            gi.dprintf( "%s: Failed to find model animation(\"%s\"). Failed to precache all '%s' weapon animation data for item->view_model(%s)\n", __func__, animationName, weaponName.c_str(), weaponViewModel.c_str() );
        }

        // Did we not find it?
        foundAll = foundAnimation;
    }

    return foundAll;
}

/**
*	@brief	Will switch the weapon to its 'newMode' if it can, unless enforced (force == true).
*	@param	ent						Entity (player client) owning the weapon state.
*	@param	newMode					Target weapon mode to transition into.
*	@param	weaponModeAnimations	Mode animation table for the active weapon.
*	@param	force					If true, bypasses canChangeMode / idle checks.
**/
void SVG_Player_Weapon_SwitchMode( svg_base_edict_t *ent, const weapon_mode_t newMode, const weapon_mode_animation_t *weaponModeAnimations, const bool force = false ) {
	// Idle states (WEAPON_MODE_IDLE, WEAPON_MODE_AIM_IDLE) can always transition into active modes immediately.
	const bool isIdleMode = ( ent->client->weaponState.mode == WEAPON_MODE_IDLE
		|| ent->client->weaponState.mode == WEAPON_MODE_AIM_IDLE );

	// Only switch if we're allowed to, currently idle, or forced.
	if ( ent->client->weaponState.canChangeMode || isIdleMode || force ) {
        // We can switch, Assign the new state's mode.
        ent->client->weaponState.oldMode = ent->client->weaponState.mode;
        ent->client->weaponState.mode = newMode;

        // Update animation state to match that of the new desired mode.
        const weapon_mode_animation_t *modeAnimation = &weaponModeAnimations[ newMode ];
        ent->client->weaponState.animation.startFrame = modeAnimation->startFrame;
        ent->client->weaponState.animation.currentFrame = modeAnimation->startFrame;
        ent->client->weaponState.animation.endFrame = modeAnimation->endFrame;
        ent->client->weaponState.animation.modelAnimationID = modeAnimation->modelAnimationID;

        // Update the animation state's time information.
        ent->client->weaponState.animation.startTime = level.time;
        ent->client->weaponState.animation.endTime = level.time + modeAnimation->duration;
        ent->client->weaponState.animation.currentTime = level.time;

        // Moved to ClientThink so that it'll be updated always.
        // Update animation change to player state.
        //ent->client->ps.gun.animationID = ( ( ent->client->ps.gun.animationID & GUN_ANIMATION_TOGGLE_BIT ) ^ GUN_ANIMATION_TOGGLE_BIT )
        //    | modeAnimation->modelAnimationID;

        // Make sure that the client's player state frame is adjusted also.
        //ent->client->ps.gunframe = modeFrames->startFrame;

        // Set mode change to true, so we can use this to update player state animation data.
        ent->client->weaponState.updatePlayerStateAnimationID = true;

        // Enforce a wait to finish animating mode before allowing yet another change.
        ent->client->weaponState.canChangeMode = false;
    }
}

/**
*   @brief  Advances the animation of the 'mode' we're currently in.
**/
const bool SVG_Player_Weapon_ProcessModeAnimation( svg_base_edict_t *ent, const weapon_mode_animation_t *weaponModeAnimation ) {
    // Debug print if we ever run into this, which we normally shouldn't.
    if ( !ent->client->pers.weapon ) {
        gi.dprintf( "%s: if ( !ent->client->pers.weapon) {..\n", __func__ );
        return false;
    }

    // Update animation change to player state.
    if ( ent->client->ps.gun.modelIndex != 0 ) {
        // Update weapon animationID with toggle bit, if necessary.
        if ( ent->client->weaponState.updatePlayerStateAnimationID ) {
            ent->client->ps.gun.animationID = ( ( ent->client->ps.gun.animationID & GUN_ANIMATION_TOGGLE_BIT ) ^ GUN_ANIMATION_TOGGLE_BIT )
                | ent->client->weaponState.animation.modelAnimationID;
        }

        // Set back to false, otherwise we'd be animation toggle bit spamming which confuses the client in
        // what frame to render for the weapon mode's animation.
        ent->client->weaponState.updatePlayerStateAnimationID = false;
    }

    // Update the animation's current time.
    ent->client->weaponState.animation.currentTime = level.time;
#if 1
    // WID: This is actually what we should be doing. However we don't, because it messes with
    // the feeling of responsiveness for client user command thinking.
    // Calculate the weapon's frame for the current moment in time.
    const int32_t oldWeaponFrame = ent->client->weaponState.animation.currentFrame;
    int32_t newWeaponFrame = 0;
    const double frameFraction = SG_AnimationFrameForTime( &newWeaponFrame, level.time,
        ent->client->weaponState.animation.startTime, 
        BASE_FRAMETIME,
        ent->client->weaponState.animation.startFrame,
        ent->client->weaponState.animation.endFrame,
        1, false );
    // Debug
    //gi.dprintf( "%s: gunFrame(%i)\n", __func__, newWeaponFrame );

    // WID: If it ever bugs out however...
    #if 0
    int32_t gunFrame = ( newWeaponFrame >= 0 ? newWeaponFrame : oldWeaponFrame );
    #else
    int32_t gunFrame = ( newWeaponFrame >= ent->client->weaponState.animation.startFrame ? newWeaponFrame : oldWeaponFrame );
    #endif
#else
    // WID: User responsive approach:
    // Get current gunframe.
    int32_t gunFrame = ent->client->weaponState.animation.currentFrame;
    // Increment.
    gunFrame++;
#endif

    // Determine whether we are finished processing the mode.
#if 1
    // Enough time has passed:
    if ( ent->client->weaponState.animation.currentTime >= ent->client->weaponState.animation.endTime 
        || ( gunFrame > ent->client->weaponState.animation.endFrame )
        // Or the animation has finished playing in general, stalling at its endFrame.
        || /*( gunFrame == -1 ||*/( frameFraction == 1 ) ) {
#else
        if ( gunFrame > ent->client->weaponState.animation.endFrame ) {
#endif
        // Enable mode switching again.
        ent->client->weaponState.canChangeMode = true;
        // Apply gun frame.
        ent->client->weaponState.animation.currentFrame = oldWeaponFrame;

        // Finished animating.
        return true;
    } else {
        // Store current gun frame.
        ent->client->weaponState.animation.currentFrame = gunFrame;
    }

    // Still animating.
    return false;
}

// Determine whether to add player state (predictable-) weapon events.
void P_Weapon_DeterminePredictableEvents( svg_base_edict_t *ent ) {
    if ( !ent->client ) {
        return;
    }

    // If an animation changed, it means its mode has changed, so we deduce the event based on that.
    if ( ent->client->ops.gun.animationID != ent->client->ps.gun.animationID ) {
        // Mode ID.
        const int32_t modeID = ent->client->weaponState.mode;
        // Add corresponding predictable player state event.
        switch ( modeID ) {
            case WEAPON_MODE_AIM_FIRE: {
				//// Determine fire animation type.
				//const int32_t fireAnimationType = PrimaryFireEvent_DetermineAnimationType( &ent->client->ps );
				//// Add event to player entity.
				//SVG_Util_AddEvent( ent, EV_WEAPON_PRIMARY_FIRE, fireAnimationType );

				// <Q2RTXP>: TODO: Implement as a predictable event.
				//SG_PlayerState_AddPredictableEvent( EV_WEAPON_PRIMARY_FIRE, 0, &ent->client->ps );
				// Fire primary fire event.
				SVG_EntityEvent_ClientWeaponPrimaryFire( ent );
				break;
			}
            case WEAPON_MODE_PRIMARY_FIRING: {
				// Fire primary fire event.
				SVG_EntityEvent_ClientWeaponPrimaryFire( ent );
				// <Q2RTXP>: TODO: Implement as a predictable event.
				//SG_PlayerState_AddPredictableEvent( EV_WEAPON_PRIMARY_FIRE, 0, &ent->client->ps );
				break;
			}
            case WEAPON_MODE_SECONDARY_FIRING: {
				SVG_EntityEvent_ClientWeaponSecondaryFire( ent );
				// <Q2RTXP>: TODO: Implement as a predictable event.
				//SG_PlayerState_AddPredictableEvent( EV_WEAPON_SECONDARY_FIRE, 0, &ent->client->ps );
				break;
			}
            case WEAPON_MODE_RELOADING: {
				SVG_EntityEvent_ClientWeaponReload( ent );
				// <Q2RTXP>: TODO: Implement as a predictable event.
				//SG_PlayerState_AddPredictableEvent( EV_WEAPON_RELOAD, 0, &ent->client->ps );
				break;
			}
            default:
                break;
        }
    }
}
/**
*   @brief  Perform the weapon's logical 'think' routine. This is Is either
*           called by SVG_Client_BeginServerFrame or ClientThink.
**/
void SVG_Player_Weapon_Think( svg_base_edict_t *ent, const bool processUserInputOnly ) {
    // If we just died, put the weapon away.
    if ( ent->health <= 0 ) {
        // Select no weapon.
        ent->client->newweapon = nullptr;
        // Apply an instant change since we're dead.
        SVG_Player_Weapon_Change( ent );
        
        // Escape, since we won't be performing any more weapon thinking from this point on until we respawn properly.
        return;
    }

	// <Q2RTXP>: TODO: Implement weapon changing in a more elegant way. This is just a quick fix to make sure the weapon will be changed when we want it to, 
	// but it causes some issues with responsiveness and feel since the change will only occur after the weapon think routine is done, 
	// which can be quite a while if the weapon has a long animation for example.
    #if 0
    if ( !ent->client->pers.weapon ) {
        if ( ent->client->newweapon ) {
            SVG_Player_Weapon_Change( ent );
        }
        return;
    }
    #endif
    
    // Call active weapon think routine if any at all.
    const bool hasActiveWeapon = ( ent->client->pers.weapon != nullptr ? true : false );
    const bool hasWeaponThinkRoutine = ( hasActiveWeapon && ent->client->pers.weapon->weaponthink != nullptr ? true : false );
	// Only perform weapon think if we have an active weapon and it has a think routine.
    if ( hasActiveWeapon && hasWeaponThinkRoutine ) {
		// Call the weapon's think routine, which handles things such as firing and reloading.
        ent->client->pers.weapon->weaponthink( ent, processUserInputOnly );

        // Determine whether to add player state (predictable-) weapon events.
        P_Weapon_DeterminePredictableEvents( ent );
    }
}