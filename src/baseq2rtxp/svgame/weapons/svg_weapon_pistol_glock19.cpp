/********************************************************************
*
*
*	SVGame: Pistol Weapon Implementation.
*
*
********************************************************************/
#include "svgame/svg_local.h"
#include "svgame/svg_weapons.h"

#include "svgame/player/svg_player_client.h"

#include "sharedgame/sg_means_of_death.h"
#include "sharedgame/sg_muzzleflashes.h"
#include "sharedgame/sg_tempentity_events.h"

//! Enable to have the pistol auto reload when an empty clip occures while engaged in target aiming fire mode.
//#define WEAPON_PISTOL_ENABLE_RELOAD_ON_AIMFIRE_EMPTY_CLIP


/**
*
*
*	Pistol Item Configuration:
*
*
**/
//! Bullet Spread for default firing.
static constexpr double PRIMARY_FIRE_BULLET_MIN_HSPREAD = 225.;
static constexpr double PRIMARY_FIRE_BULLET_MIN_VSPREAD = 225.;
//! Maximum Recoil Spread for default firing.
static constexpr double PRIMARY_FIRE_BULLET_RECOIL_MAX_HSPREAD = 950. * 4;
static constexpr double PRIMARY_FIRE_BULLET_RECOIL_MAX_VSPREAD = 950. * 4;
//! Recoil Spread for aimed targetting secondary fire.
static constexpr double SECONDARY_FIRE_BULLET_HSPREAD = 50.;
static constexpr double SECONDARY_FIRE_BULLET_VSPREAD = 50.;

/**
*   Pistol 'Weapon' Item Info.
**/
weapon_item_info_t pistolGlock19ItemInfo = {
    // These are dynamically loaded from the SKM(IQM) model data.
    // COULD be set by hand... if you want to. lol.
    .modeAnimations/*[ WEAPON_MODE_MAX ]*/ = {
        { .skmAnimationName = "idle" },     // WEAPON_MODE_IDLE
        { .skmAnimationName = "draw" },     // WEAPON_MODE_DRAWING
        { .skmAnimationName = "holster" },  // WEAPON_MODE_HOLSTERING
        { .skmAnimationName = "fire" },     // WEAPON_MODE_PRIMARY_FIRING
        { .skmAnimationName = "" },         // [UNUSED] WEAPON_MODE_SECONDARY_FIRING
        { .skmAnimationName = "reload" },   // WEAPON_MODE_RELOADING
        { .skmAnimationName = "aim_in" },   // WEAPON_MODE_AIM_IN
        { .skmAnimationName = "aim_fire" }, // WEAPON_MODE_AIM_FIRE
        { .skmAnimationName = "aim_idle" }, // WEAPON_MODE_AIM_IDLE
        { .skmAnimationName = "aim_out" },  // WEAPON_MODE_AIM_OUT
        //{ nullptr },  // WEAPON_MODE_MAX
    },

    // TODO: Move quantity etc from gitem_t into this struct.
};

/**
*   @brief  Precache animation information.
**/
void Weapon_Pistol_Glock19_Precached( const gitem_t *item ) {
    // Precache the view model animation data for each weapon mode described in our pistolGlock19ItemInfo struct.
    SVG_Player_Weapon_PrecacheItemInfo( &pistolGlock19ItemInfo, item->classname, item->view_model );
}



/**
*
*
*   Pistol Function Implementations:
*
*
**/
/**
*   @brief  Supplements the Primary Firing routine by actually performing a 'single bullet' shot.
**/
void weapon_pistol_glock19_fire_bullet( svg_base_edict_t *ent, const Vector3 &shotOffset, const int32_t shotDamage = 10, const double &additionalKick = 2. ) {
    // Get weapon state.
    svg_client_t::weapon_state_s *weaponState = &ent->client->weaponState;
    // Get the current recoil amount.
    const double recoilAmount = SVG_Client_GetFinalRecoilFactor( ent );


    // Calculate the kick force based on the amount of recoil we got.
    const double shotKick = 2 + ( additionalKick * recoilAmount );

    // Get references to client forward/right vectors.
    const Vector3 &viewForward = ent->client->viewMove.viewForward;
    const Vector3 &viewRight = ent->client->viewMove.viewRight;
    // Determine shot kick offset.
    ent->client->weaponKicks.offsetOrigin = QM_Vector3Scale( viewForward, -shotKick );
    ent->client->weaponKicks.offsetAngles[ 0 ] = -shotKick;

    // Project from shotOffset(source origin) to shot destination to determine the actual shot start.
    //const Vector3 shotOffset = { 0.f, 0.f, (float)ent->viewheight };
    const Vector3 shotStart = SVG_Player_ProjectDistance( ent, ent->s.origin, shotOffset, viewForward, viewRight );

    // Determine spread value based on the recoil amount.
    const double bulletHSpread = PRIMARY_FIRE_BULLET_MIN_HSPREAD + ( PRIMARY_FIRE_BULLET_RECOIL_MAX_HSPREAD * recoilAmount );
    const double bulletVSpread = PRIMARY_FIRE_BULLET_MIN_VSPREAD + ( PRIMARY_FIRE_BULLET_RECOIL_MAX_VSPREAD * recoilAmount );

    // Fire the actual bullet itself.
    fire_bullet( ent,
        &shotStart.x, &viewForward.x, shotDamage, shotKick,
        bulletHSpread, bulletVSpread,
        MEANS_OF_DEATH_HIT_PISTOL
    );
}

/**
*   @brief  Supplements the Primary Firing routine by actually performing a 'single bullet' shot.
**/
void weapon_pistol_glock19_primary_fire( svg_base_edict_t *ent ) {
    // Default damage value.
    static constexpr int32_t shotDamage = 10;
    // Additional recoil kick force strength.
    static constexpr double additionalKick = 4.;
    // Project from shotOffset(source origin) to shot destination to determine the actual shot start.
    const Vector3 shotOffset = { 0.f, 0.f, (float)ent->viewheight };

    // Fire shot.
    weapon_pistol_glock19_fire_bullet( ent, shotOffset, shotDamage, additionalKick );

    // Get references to client forward/right vectors.
    const Vector3 &viewForward = ent->client->viewMove.viewForward;
    const Vector3 &viewRight = ent->client->viewMove.viewRight;

    // Project muzzleflash destination from source to source+offset, and clip it to any obstacles.
    Vector3 muzzleFlashOffset = { 16.f, 10.f, (float)ent->viewheight };
    //SVG_Player_ProjectDistance( ent, ent->s.origin, &muzzleFlashOffset.x, &forward.x, &right.x, &start.x );
    Vector3 muzzleFlashOrigin = SVG_MuzzleFlash_ProjectAndTraceToPoint( ent, muzzleFlashOffset, viewForward, viewRight );

    // Send a muzzle flash event.
    gi.WriteUint8( svc_muzzleflash );
    gi.WriteInt16( g_edict_pool.NumberForEdict( ent ) ); //ent - g_edicts );
    gi.WriteUint8( MZ_PISTOL /*| is_silenced*/ );
    gi.multicast( &muzzleFlashOrigin/*ent->s.origin*/, MULTICAST_PVS, false );

    // Notify we're making noise.
    SVG_PlayerNoise_MakeNoise( ent, &muzzleFlashOrigin.x, PLAYER_NOISE_WEAPON );

    // Decrease clip ammo.
    //if ( !( (int)dmflags->value & DF_INFINITE_AMMO ) )
    ent->client->pers.weapon_clip_ammo[ ent->client->pers.weapon->weapon_index ]--;

}
/**
*   @brief  Supplements the Secondary Firing routine by actually performing a more precise 'single bullet' shot.
**/
void weapon_pistol_glock19_aim_fire( svg_base_edict_t *ent ) {
    constexpr int32_t shotDamage = 14;
    constexpr int32_t recoilKick = 10;
    // Project from shotOffset(source origin) to shot destination to determine the actual shot start.
    const Vector3 shotOffset = { 0.f, 0.f, (float)ent->viewheight };

    // Fire shot.
    weapon_pistol_glock19_fire_bullet( ent, shotOffset, shotDamage, recoilKick );

    // Get references to client forward/right vectors.
    const Vector3 &viewForward = ent->client->viewMove.viewForward;
    const Vector3 &viewRight = ent->client->viewMove.viewRight;

    // Project muzzleflash destination from source to source+offset, and clip it to any obstacles.
    vec3_t muzzleFlashOffset = { 16, 0, (float)ent->viewheight };
    //SVG_Player_ProjectDistance( ent, ent->s.origin, &muzzleFlashOffset.x, &forward.x, &right.x, &start.x );
    Vector3 muzzleFlashOrigin = SVG_MuzzleFlash_ProjectAndTraceToPoint( ent, muzzleFlashOffset, viewForward, viewRight );

    // Send a muzzle flash event.
    gi.WriteUint8( svc_muzzleflash );
    gi.WriteInt16( g_edict_pool.NumberForEdict( ent ) );//ent - g_edicts );
    gi.WriteUint8( MZ_PISTOL /*| is_silenced*/ );
    gi.multicast( &muzzleFlashOrigin, MULTICAST_PVS, false );

    // Notify we're making noise.
    SVG_PlayerNoise_MakeNoise( ent, &muzzleFlashOrigin.x, PLAYER_NOISE_WEAPON );

    // Decrease clip ammo.
    //if ( !( (int)dmflags->value & DF_INFINITE_AMMO ) )
    ent->client->pers.weapon_clip_ammo[ ent->client->pers.weapon->weapon_index ]--;

}
/**
*   @brief  Will do the maths to reload the weapon clip.
**/
static const bool weapon_pistol_glock19_reload_clip( svg_base_edict_t *ent ) {
    // Clip capacity.
    const int32_t clipCapacity = ent->client->pers.weapon->clip_capacity;
    // Ammo to stuff into the clip.
    int32_t clipAmmo = clipCapacity;
    // Get total ammo amount.
    int32_t totalAmmo = ent->client->pers.inventory[ ent->client->ammo_index ];
    if ( clipCapacity > totalAmmo ) {
        clipAmmo = totalAmmo;
    }
    // This ends badly for the player, no more ammo to reload with.
    if ( totalAmmo <= 0 ) {
        return false;
    }

    // Refill the clip ammo.
    ent->client->pers.weapon_clip_ammo[ ent->client->pers.weapon->weapon_index ] = clipAmmo;
    // Subtract the total clip ammo from the carrying inventory ammo.
    ent->client->pers.inventory[ ent->client->ammo_index ] -= clipAmmo;

    // Return true if we reloaded succesfully.
    return true;
}
/**
*   @brief  Will play out of ammo sound.
**/
static void weapon_pistol_glock19_no_ammo( svg_base_edict_t *ent ) {
    // Reset recoil.
    ent->client->weaponState.recoil = {};

    if ( level.time >= ent->client->weaponState.timers.lastEmptyWeaponClick ) {
		// <Q2RTXP>: Use entity event system for no ammo sound.
		// Spawn a temporary entity event for the no ammo sound.
		// The other can then be predicted by the client.
		gi.sound( ent, CHAN_VOICE, gi.soundindex( "weapons/pistol/noammo.wav" ), 1, ATTN_NORM, 0 );

        ent->client->weaponState.timers.lastEmptyWeaponClick = level.time + 75_ms;
    }
}

/**
*   @brief  Helper method for primary fire routine.
**/
static void Weapon_Pistol_AddRecoil( svg_client_t::weapon_state_s *weaponState, const float amount, QMTime accumulatedTime ) {
    // Add accumulated time.
    weaponState->recoil.accumulatedTime += accumulatedTime;
    // Increment recoil heavily.
    weaponState->recoil.weaponFactor += amount;
    // Make sure we can't exceed 1.0 limit.
    if ( weaponState->recoil.weaponFactor >= 1.0f ) {
        weaponState->recoil.weaponFactor = 1.0f;
    }
}

/**
*   @brief  Processes responses to the user input.
**/
static void Weapon_Pistol_ProcessUserInput( svg_base_edict_t *ent ) {
    // Acquire weapon state.
    svg_client_t::weapon_state_s *weaponState = &ent->client->weaponState;
    // Acquire user button input states.
    svg_client_t::userinput_s &userInput = ent->client->userInput;

    /**
    *   AIMING Path: We're AIMING, if the current MODE(and animation) >= WEAPON_MODE_AIM_IN
    **/
    if ( ent->client->weaponState.mode >= WEAPON_MODE_AIM_IN ) {
        // If we're still aiming, but IDLE, respond to key presses again:
        if ( ent->client->weaponState.mode == WEAPON_MODE_AIM_IDLE ) {
            // Engage into aiming out mode in case the SECONDARY_FIRE button isn't HELD anymore.
            if ( !( ent->client->userInput.heldButtons & BUTTON_SECONDARY_FIRE ) ) {
                // Switch to aim out mode.
                SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_AIM_OUT, pistolGlock19ItemInfo.modeAnimations, false );
                // Revert POV.
                SVG_Player_ResetPlayerStateFOV( ent->client );
                // Exit.
                return;
            }

            // Attempt to fire:
            if ( ( ent->client->userInput.pressedButtons & BUTTON_PRIMARY_FIRE ) ) {
                // Switch to Firing mode if we have Clip Ammo:
                if ( ent->client->pers.weapon_clip_ammo[ ent->client->pers.weapon->weapon_index ] > 0 ) {
                    //gi.dprintf( "%s: isAiming -> SwitchMode( WEAPON_MODE_AIM_FIRE )\n", __func__ );
                    SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_AIM_FIRE, pistolGlock19ItemInfo.modeAnimations, false );
                    // No ammo audio.
                } else {
                    // When enabled, will move out of isAiming mode, reset FOV, and perform a reload, upon
                    // which if secondary fire is still pressed, it'll return to aiming in.
                    #ifdef WEAPON_PISTOL_ENABLE_RELOAD_ON_AIMFIRE_EMPTY_CLIP
                    // We need to have enough ammo left to reload with.
                    if ( ent->client->pers.inventory[ ent->client->ammo_index ] > 0 ) {
                        //gi.dprintf( "%s: isAiming -> SwitchMode( WEAPON_MODE_AIM_RELOADING )\n", __func__ );
                        // Exit isAiming mode.
                        weaponState->aimState.isAiming = false;
                        // Restore the original FOV.
                        SVG_Player_ResetPlayerStateFOV( ent->client );
                        // Screen should be lerping back to FOV, engage into reload mode.
                        SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_RELOADING, pistolGlock19ItemInfo.modeFrames, false );
                    } else {
                        // Play out of ammo click sound.
                        weapon_pistol_glock19_no_ammo( ent );
                    }
                    #else
                    // Play out of ammo click sound.
                    weapon_pistol_glock19_no_ammo( ent );
                    #endif
                }
            }
        }
    /**
    *   REGULAR Path: We're NOT aiming, the current MODE(and animation) <= WEAPON_MODE_RELOADING
    **/
    } else {
        /**
        *   Prevent further input if we're holstering or drawing the weapon.
        **/
        if ( ent->client->weaponState.mode == WEAPON_MODE_DRAWING || ent->client->weaponState.mode == WEAPON_MODE_HOLSTERING ) {
            return;
        }

        /**
        *   Secondary Fire Button Implementation: "Aim In" to engage for 'isAiming' Mode:
        **/
        if ( ( ( ent->client->userInput.pressedButtons & BUTTON_SECONDARY_FIRE ) ||
            ( ent->client->userInput.heldButtons & BUTTON_SECONDARY_FIRE ) ) //( ent->client->buttons & BUTTON_SECONDARY_FIRE ) 
            && ent->client->weaponState.mode < WEAPON_MODE_RELOADING ) {
                //gi.dprintf( "%s: NOT isAiming -> SwitchMode( WEAPON_MODE_AIM_IN )\n", __func__ );
                SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_AIM_IN, pistolGlock19ItemInfo.modeAnimations, false );
		/**
		*	@brief	Primary Fire Button Implementation:
		**/
		} else if ( ( ent->client->userInput.pressedButtons & BUTTON_PRIMARY_FIRE ) /*&& ( ent->client->buttons & BUTTON_ATTACK )*/ ) {
			// Switch to Firing mode if we have Clip Ammo:
			if ( ent->client->pers.weapon_clip_ammo[ ent->client->pers.weapon->weapon_index ] > 0 ) {
				// Allow for rapidly firing, causing an increase in recoil.
				const QMTime &timeLastPrimaryFire = weaponState->timers.lastPrimaryFire;
				// Compute actual elapsed time since last shot. If first shot, use large duration to trigger steady fire.
				const QMTime recoilTime = ( timeLastPrimaryFire > 0_ms )
					? ( level.time - timeLastPrimaryFire )
					: 10_sec;

				// Minimum refire interval (first 3 frames = 75ms). If clicked faster than 75ms, ignore.
				constexpr QMTime timeMinRefire = 75_ms;
				if ( recoilTime < timeMinRefire ) {
					return;
				}

				// When a shot is fired right after 75_ms (first 3 frames of the weapon up to 150ms).
				constexpr QMTime timeRecoilStageA = 150_ms;
				// When a shot is fired right after 150_ms (up to 225ms).
				constexpr QMTime timeRecoilStageB = 225_ms;
				// When a shot is fired right after 225_ms (up to 275ms).
				constexpr QMTime timeRecoilStageC = 275_ms;
				// When a shot is fired right after 275_ms (up to 350ms).
				constexpr QMTime timeRecoilStageCap = 350_ms;

				// Fire for stage A:
				if ( recoilTime < timeRecoilStageA ) {
					// Add recoil.
					Weapon_Pistol_AddRecoil( weaponState, 0.15f, 75_ms );
					// Engage FORCEFULLY in another Primary Firing mode.
					SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_PRIMARY_FIRING, pistolGlock19ItemInfo.modeAnimations, true );
					// Output total
					//gi.dprintf( "%s: Pistol is rapidly firing(Recoil Stage: A [lastPrimaryFire(%llu), level.time(%llu), recoil(%f)]\n", __func__, timeLastPrimaryFire.Milliseconds(), level.time.Milliseconds(), weaponState->recoil.amount );
				// Fire for stage B:
				} else if ( recoilTime < timeRecoilStageB ) {
					// Add recoil.
					Weapon_Pistol_AddRecoil( weaponState, 0.25f, 150_ms );
					// Engage FORCEFULLY in another Primary Firing mode.
					SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_PRIMARY_FIRING, pistolGlock19ItemInfo.modeAnimations, true );
					// Output total
					//gi.dprintf( "%s: Pistol is rapidly firing(Recoil Stage: B [lastPrimaryFire(%llu), level.time(%llu), recoil(%f)]\n", __func__, timeLastPrimaryFire.Milliseconds(), level.time.Milliseconds(), weaponState->recoil.amount );                // Fire for stage C:
				} else if ( recoilTime < timeRecoilStageC ) {
					// Add recoil.
					Weapon_Pistol_AddRecoil( weaponState, 0.30f, 225_ms );
					// Engage FORCEFULLY in another Primary Firing mode.
					SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_PRIMARY_FIRING, pistolGlock19ItemInfo.modeAnimations, true );
					// Output total
					//gi.dprintf( "%s: Pistol is rapidly firing(Recoil Stage: C [lastPrimaryFire(%llu), level.time(%llu), recoil(%f)]\n", __func__, timeLastPrimaryFire.Milliseconds(), level.time.Milliseconds(), weaponState->recoil.amount );
				} else if ( recoilTime < timeRecoilStageCap ) {
					// Add recoil.
					Weapon_Pistol_AddRecoil( weaponState, 0.45f, 275_ms );
					// Engage FORCEFULLY in another Primary Firing mode.
					SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_PRIMARY_FIRING, pistolGlock19ItemInfo.modeAnimations, true );
					// Output total
					//gi.dprintf( "%s: Pistol is rapidly firing(Recoil Stage: C [lastPrimaryFire(%llu), level.time(%llu), recoil(%f)]\n", __func__, timeLastPrimaryFire.Milliseconds(), level.time.Milliseconds(), weaponState->recoil.amount );
					// 
				// The player waited long enough to fire steady again:
				} else {
					// Reset recoil.
					weaponState->recoil = {};

					//gi.dprintf( "%s: Pistol is steady firing! [lastPrimaryFire(%llu), level.time(%llu)]\n", __func__, timeLastPrimaryFire.Milliseconds(), level.time.Milliseconds(), weaponState->recoil.amount );
					SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_PRIMARY_FIRING, pistolGlock19ItemInfo.modeAnimations, false );
				}
			// Attempt to reload otherwise:
            } else {
                // Reset recoil.
                ent->client->weaponState.recoil = {};

                // We need to have enough ammo left to reload with:
                if ( ent->client->pers.inventory[ ent->client->ammo_index ] > 0 ) {
                    SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_RELOADING, pistolGlock19ItemInfo.modeAnimations, false );
                // Play out of ammo click sound:
                } else {
                    weapon_pistol_glock19_no_ammo( ent );
                }
            }
            return;
		/**
		*	Reload Button Implementation:
		**/
		} else if ( ent->client->userInput.pressedButtons & BUTTON_RELOAD ) {
			// Only reload if the clip is not already at full capacity.
			if ( ent->client->pers.weapon_clip_ammo[ ent->client->pers.weapon->weapon_index ] >= ent->client->pers.weapon->clip_capacity ) {
				return;
			}
			// Reset recoil.
			ent->client->weaponState.recoil = {};

			// We need to have enough ammo left to reload with.
			if ( ent->client->pers.inventory[ ent->client->ammo_index ] > 0 ) {
				SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_RELOADING, pistolGlock19ItemInfo.modeAnimations, false );
			} else {
				// Play out of ammo click sound.
				weapon_pistol_glock19_no_ammo( ent );
			}
			return;
		}
	}
}
/**
*	@brief	Pistol Weapon Think function acting as a 'State Machine'.
*			Advances the current mode's animation and executes its actions/completions
*			first, then processes user input when the mode allows it.
*	@param	ent						Entity (player client) wielding the Glock 19.
*	@param	processUserInputOnly	True when invoked from usercmd processing.
**/
void Weapon_Pistol_Glock19( svg_base_edict_t *ent, const bool processUserInputOnly ) {
	/**
	*	Sanity check: ensure entity and client state are valid.
	**/
	if ( !ent || !ent->client ) {
		return;
	}

	/**
	*	Advance animation frames of the active weapon mode.
	**/
	const bool isDoneAnimating = SVG_Player_Weapon_ProcessModeAnimation( ent, &pistolGlock19ItemInfo.modeAnimations[ ent->client->weaponState.mode ] );

	/**
	*	Execute active mode actions and completion transitions BEFORE processing new user input,
	*	so reload/draw/aim-out completions are never skipped by an immediate next-frame input.
	**/
	if ( ent->client->weaponState.mode >= WEAPON_MODE_AIM_IN ) {
		if ( ent->client->weaponState.mode == WEAPON_MODE_AIM_IN ) {
			// Adjust the POV.
			if ( ent->client->weaponState.animation.currentFrame >= ent->client->weaponState.animation.startFrame ) {
				// Zoomed POV.
				ent->client->ps.fov = 45;
				// Disable any possible active sounds.
				ent->client->weaponState.activeSound = 0;
			}

			// Transition to AIM_IDLE once aim-in completes.
			if ( isDoneAnimating || level.time >= ent->client->weaponState.animation.endTime ) {
				SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_AIM_IDLE, pistolGlock19ItemInfo.modeAnimations, false );
			}
		// isAiming -> Idle:
		} else if ( ent->client->weaponState.mode == WEAPON_MODE_AIM_IDLE ) {

		// isAiming -> Fire:
		} else if ( ent->client->weaponState.mode == WEAPON_MODE_AIM_FIRE ) {
			// Fire the aim bullet once per cycle when reaching or passing startFrame.
			if ( ent->client->weaponState.animation.currentFrame >= ent->client->weaponState.animation.startFrame ) {
				if ( ent->client->weaponState.timers.lastAimedFire < ent->client->weaponState.animation.startTime ) {
					// Fire the pistol bullet.
					weapon_pistol_glock19_aim_fire( ent );
					// Store the time we last 'aim fired'.
					ent->client->weaponState.timers.lastAimedFire = level.time;
				}
			}
			if ( isDoneAnimating || level.time >= ent->client->weaponState.animation.endTime ) {
				// Back to aim idle.
				SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_AIM_IDLE, pistolGlock19ItemInfo.modeAnimations, false );
			}
		// isAiming -> "Aim Out":
		} else if ( ent->client->weaponState.mode == WEAPON_MODE_AIM_OUT ) {
			// Restore the original FOV.
			SVG_Player_ResetPlayerStateFOV( ent->client );

			// When aim out animation completes, return to normal idle.
			if ( isDoneAnimating || level.time >= ent->client->weaponState.animation.endTime ) {
				// Disengage aiming state.
				ent->client->weaponState.aimState = {};
				// Back to idle.
				SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_IDLE, pistolGlock19ItemInfo.modeAnimations, false );
			}
		}
	/**
	*	REGULAR Path: We're NOT aiming, the current MODE(and animation) <= WEAPON_MODE_RELOADING
	**/
	} else {
		// Primary Fire:
		if ( ent->client->weaponState.mode == WEAPON_MODE_PRIMARY_FIRING ) {
			// Fire the pistol bullet once during this firing cycle when the animation reaches or passes the firing frame (+1).
			if ( ent->client->weaponState.animation.currentFrame >= ent->client->weaponState.animation.startFrame + 1 ) {
				if ( ent->client->weaponState.timers.lastPrimaryFire < ent->client->weaponState.animation.startTime ) {
					// Fire the pistol bullet.
					weapon_pistol_glock19_primary_fire( ent );
					// Store the time we last fired.
					ent->client->weaponState.timers.lastPrimaryFire = level.time;
				}
			}
			// When firing animation completes, reset recoil and return to idle.
			if ( isDoneAnimating || level.time >= ent->client->weaponState.animation.endTime ) {
				ent->client->weaponState.recoil.accumulatedTime = QMTime::FromMilliseconds( 0 );
				ent->client->weaponState.recoil.weaponFactor = 0.f;
				// Switch to Idle.
				SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_IDLE, pistolGlock19ItemInfo.modeAnimations, false );
			}
		// Reload Weapon:
		} else if ( ent->client->weaponState.mode == WEAPON_MODE_RELOADING ) {
			// Start playing clip reload sound at animation start.
			if ( ent->client->weaponState.animation.startTime == level.time ) {
				ent->client->weaponState.activeSound = gi.soundindex( "weapons/pistol/reload.wav" );
			// Stop reload sound after 1400ms.
			} else if ( level.time >= ent->client->weaponState.animation.startTime + 1400_ms ) {
				ent->client->weaponState.activeSound = 0;
			}
			// Refill the clip and return to idle when reload animation completes.
			if ( isDoneAnimating || level.time >= ent->client->weaponState.animation.endTime ) {
				// Reload clip ammo from inventory.
				weapon_pistol_glock19_reload_clip( ent );
				// Switch to idle.
				SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_IDLE, pistolGlock19ItemInfo.modeAnimations, false );
			}
		// Draw Weapon:
		} else if ( ent->client->weaponState.mode == WEAPON_MODE_DRAWING ) {
			// Start playing drawing weapon sound at the very first frame.
			if ( ent->client->weaponState.animation.currentFrame == ent->client->weaponState.animation.startFrame ) {
				ent->client->weaponState.activeSound = gi.soundindex( "weapons/pistol/draw.wav" );
				ent->client->weaponState.timers.lastDrawn = level.time;
			}
			// Enough time has passed, shutdown the sound.
			if ( ent->client->weaponState.timers.lastDrawn <= ( level.time - 250_ms ) ) {
				ent->client->weaponState.activeSound = 0;
			}
			// When drawing animation completes, switch to idle state so player can fire.
			if ( isDoneAnimating || level.time >= ent->client->weaponState.animation.endTime ) {
				ent->client->weaponState.activeSound = 0;
				SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_IDLE, pistolGlock19ItemInfo.modeAnimations, false );
			}
		// Holster Weapon:
		} else if ( ent->client->weaponState.mode == WEAPON_MODE_HOLSTERING ) {
			// Start playing holster weapon sound at the very first frame.
			if ( ent->client->weaponState.animation.currentFrame == ent->client->weaponState.animation.startFrame ) {
				ent->client->weaponState.activeSound = gi.soundindex( "weapons/pistol/holster.wav" );
				ent->client->weaponState.timers.lastHolster = level.time;
			}
			// Enough time has passed, shutdown the sound.
			if ( ent->client->weaponState.timers.lastHolster <= ( level.time - 250_ms ) ) {
				ent->client->weaponState.activeSound = 0;
			}
			// Failsafe: if holstering completed without a pending newweapon (e.g. cancelled switch), draw weapon back up.
			if ( !ent->client->newweapon && ( isDoneAnimating || level.time >= ent->client->weaponState.animation.endTime ) ) {
				ent->client->weaponState.activeSound = 0;
				SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_DRAWING, pistolGlock19ItemInfo.modeAnimations, true );
			}
		}
	}

	/**
	*	Process user input if the weapon mode allows it.
	**/
	if ( ent->client->weaponState.mode == WEAPON_MODE_IDLE
		|| ent->client->weaponState.mode == WEAPON_MODE_AIM_IDLE
		|| ent->client->weaponState.mode == WEAPON_MODE_PRIMARY_FIRING
		|| isDoneAnimating
		|| processUserInputOnly == true ) {
		Weapon_Pistol_ProcessUserInput( ent );
	}
}