/********************************************************************
*
*
*	SVGame: Fists 'Weapon' Implementation.
*
*
********************************************************************/
#include "svgame/svg_local.h"
#include "svgame/svg_weapons.h"

#include "sharedgame/sg_muzzleflashes.h"


/**
*
*
*	Fists Item Configuration:
*
*
**/
/**
*   Fists 'Weapon' Item Info.
**/
weapon_item_info_t fistsItemInfo = {
    // These are dynamically loaded from the SKM(IQM) model data.
    // COULD be set by hand... if you want to. lol.
    .modeAnimations/*[ WEAPON_MODE_MAX ]*/ = {
        {.skmAnimationName = "idle" },          // WEAPON_MODE_IDLE
        {.skmAnimationName = "draw" },          // WEAPON_MODE_DRAWING
        {.skmAnimationName = "holster" },       // WEAPON_MODE_HOLSTERING
        {.skmAnimationName = "primary_fire" },  // WEAPON_MODE_PRIMARY_FIRING
        {.skmAnimationName = "secondary_fire" },// [UNUSED] WEAPON_MODE_SECONDARY_FIRING
        {.skmAnimationName = "" },              // [UNUSED] WEAPON_MODE_RELOADING
        {.skmAnimationName = "" },              // [UNUSED] WEAPON_MODE_AIM_IN
        {.skmAnimationName = "" },              // [UNUSED] WEAPON_MODE_AIM_FIRE
        {.skmAnimationName = "" },              // [UNUSED] WEAPON_MODE_AIM_IDLE
        {.skmAnimationName = "" },              // [UNUSED] WEAPON_MODE_AIM_OUT
        //{ nullptr },  // WEAPON_MODE_MAX
    },

    // TODO: Move quantity etc from gitem_t into this struct.
};

/**
*   @brief  Precache animation information.
**/
void Weapon_Fists_Precached( const gitem_t *item ) {
    // Precache the view model animation data for each weapon mode described in our fistsItemInfo struct.
    SVG_Player_Weapon_PrecacheItemInfo( &fistsItemInfo, item->classname, item->view_model );
}



/**
*
*
*   Pistol Function Implementations:
*
*
**/
/**
*   @brief
**/
const bool fire_hit_punch_impact( svg_base_edict_t *self, const Vector3 &start, const Vector3 &aimDir, const int32_t damage, const int32_t kick );
void weapon_fists_primary_fire( svg_base_edict_t *ent ) {
    Vector3      start;
    Vector3     forward, right;
    int         damage = 1;
    int         kick = 8;

    // TODO: These are already calculated, right?
    // Calculate angle vectors.
    QM_AngleVectors( ent->client->viewMove.viewAngles, &forward, &right, NULL );
    // Determine shot kick offset.
    VectorScale( forward, -2, ent->client->weaponKicks.offsetOrigin );
    ent->client->weaponKicks.offsetAngles[ 0 ] = 2;
    ent->client->weaponKicks.offsetAngles[ 1 ] = -2; // Left punch angle.

    // Project from source to shot destination.
    Vector3 fistOffset = { 0.f, -10.f, (float)ent->viewheight - 5.5f }; // VectorSet( offset, 0, 8, ent->viewheight - 8 );
    start = SVG_Player_ProjectDistance( ent, ent->s.origin, fistOffset, forward, right ); //SVG_Player_ProjectSource( ent, ent->s.origin, offset, forward, right, start );

    // Fire the actual bullet itself.
    //fire_bullet( ent, start, forward, damage, kick, PRIMARY_FIRE_BULLET_HSPREAD, PRIMARY_FIRE_BULLET_VSPREAD, MOD_CHAINGUN );
    if ( fire_hit_punch_impact( ent, start, &forward.x, 5, 55 ) ) {
        // Send a muzzle flash event.
        gi.WriteUint8( svc_muzzleflash );
        gi.WriteInt16( g_edict_pool.NumberForEdict( ent ) );//ent - g_edicts );
        gi.WriteUint8( MZ_FIST_LEFT /*| is_silenced*/ );
        gi.multicast( &ent->s.origin, MULTICAST_PVS, false );
    }

    // Notify we're making noise.
    SVG_PlayerNoise_MakeNoise( ent, start, PLAYER_NOISE_WEAPON );
}
/**
*   @brief  
**/
void weapon_fists_secondary_fire( svg_base_edict_t *ent ) {
    Vector3     start;
    Vector3     forward, right;
    int         damage = 1;
    int         kick = 8;

    // TODO: These are already calculated, right?
    // Calculate angle vectors.
    QM_AngleVectors( ent->client->viewMove.viewAngles, &forward, &right, NULL );
    // Determine shot kick offset.
    VectorScale( forward, -2, ent->client->weaponKicks.offsetOrigin );
    ent->client->weaponKicks.offsetAngles[ 0 ] = 2;
    ent->client->weaponKicks.offsetAngles[ 1 ] = 2; // Right punch angle.

    // Project from source to shot destination.
    Vector3 fistOffset = { 0.f, 10.f, (float)ent->viewheight - 5.5f }; // VectorSet( offset, 0, 8, ent->viewheight - 8 );
    start = SVG_Player_ProjectDistance( ent, ent->s.origin, fistOffset, forward, right ); //SVG_Player_ProjectSource( ent, ent->s.origin, offset, forward, right, start );

    // Fire the actual bullet itself.
    //fire_bullet( ent, start, forward, damage, kick, PRIMARY_FIRE_BULLET_HSPREAD, PRIMARY_FIRE_BULLET_VSPREAD, MOD_CHAINGUN );
    if ( fire_hit_punch_impact( ent, &start.x, &forward.x, 8, 85 ) ) {
        // Send a muzzle flash event.
        gi.WriteUint8( svc_muzzleflash );
        gi.WriteInt16( g_edict_pool.NumberForEdict( ent ) );
        gi.WriteUint8( MZ_FIST_RIGHT /*| is_silenced*/ );
        gi.multicast( &ent->s.origin, MULTICAST_PVS, false );
    }

    // Notify we're making noise.
    SVG_PlayerNoise_MakeNoise( ent, &start.x, PLAYER_NOISE_WEAPON );
}

/**
*	@brief	Processes user button inputs for fists (punching).
*	@param	ent		Player client edict.
**/
static void Weapon_Fists_ProcessUserInput( svg_base_edict_t *ent ) {
	/**
	*	Sanity checks: ensure entity and client state are valid.
	**/
	if ( !ent || !ent->client ) {
		return;
	}

	/**
	*	Prevent input while drawing or holstering.
	**/
	if ( ent->client->weaponState.mode == WEAPON_MODE_DRAWING || ent->client->weaponState.mode == WEAPON_MODE_HOLSTERING ) {
		return;
	}

	/**
	*	Primary Fire: Left punch fist.
	**/
	if ( ( ent->client->userInput.pressedButtons | ent->client->userInput.heldButtons ) & BUTTON_PRIMARY_FIRE ) {
		SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_PRIMARY_FIRING, fistsItemInfo.modeAnimations, false );
		return;
	/**
	*	Secondary Fire: Right punch fist.
	**/
	} else if ( ( ent->client->userInput.pressedButtons | ent->client->userInput.heldButtons ) & BUTTON_SECONDARY_FIRE ) {
		SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_SECONDARY_FIRING, fistsItemInfo.modeAnimations, false );
		return;
	}
}

/**
*	@brief	Fists weapon think function acting as a state machine.
*	@param	ent						Player client edict.
*	@param	processUserInputOnly	True when called from usercmd processing to poll input only.
**/
void Weapon_Fists( svg_base_edict_t *ent, const bool processUserInputOnly ) {
	/**
	*	Sanity checks: ensure entity and client state are valid.
	**/
	if ( !ent || !ent->client ) {
		return;
	}

	/**
	*	Advance animation frames for the active mode.
	**/
	const bool isDoneAnimating = SVG_Player_Weapon_ProcessModeAnimation( ent, &fistsItemInfo.modeAnimations[ ent->client->weaponState.mode ] );

	/**
	*	Execute active weapon mode actions and completion transitions BEFORE processing new user input,
	*	so punch/draw completions are never skipped by an immediate next-frame input.
	**/
	// Primary Fire: throws a left punch fist.
	if ( ent->client->weaponState.mode == WEAPON_MODE_PRIMARY_FIRING ) {
		// Play a sway sound once at the start of the punch animation.
		if ( ent->client->weaponState.animation.currentFrame == ent->client->weaponState.animation.startFrame ) {
			std::string swayFile = "weapons/fists/sway0";
			swayFile += std::to_string( irandom( 1, 5 ) );
			swayFile += ".wav";
			ent->client->weaponState.activeSound = gi.soundindex( swayFile.c_str() );
		}

		// Silence sway sound after 200ms has elapsed from animation start.
		if ( level.time >= ent->client->weaponState.animation.startTime + 200_ms ) {
			ent->client->weaponState.activeSound = 0;
		}

		// Fire hit trace once per swing when reaching or passing the sweet spot frame (+8).
		if ( ent->client->weaponState.animation.currentFrame >= ent->client->weaponState.animation.startFrame + 8 ) {
			if ( ent->client->weaponState.timers.lastPrimaryFire < ent->client->weaponState.animation.startTime ) {
				weapon_fists_primary_fire( ent );
				ent->client->weaponState.timers.lastPrimaryFire = level.time;
			}
		}

		// Once punch animation completes, transition back to idle.
		if ( isDoneAnimating || level.time >= ent->client->weaponState.animation.endTime ) {
			ent->client->weaponState.activeSound = 0;
			SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_IDLE, fistsItemInfo.modeAnimations, false );
		}
	// Secondary Fire: throws a right punch fist.
	} else if ( ent->client->weaponState.mode == WEAPON_MODE_SECONDARY_FIRING ) {
		// Play a sway sound once at the start of the punch animation.
		if ( ent->client->weaponState.animation.currentFrame == ent->client->weaponState.animation.startFrame ) {
			std::string swayFile = "weapons/fists/sway0";
			swayFile += std::to_string( irandom( 1, 5 ) );
			swayFile += ".wav";
			ent->client->weaponState.activeSound = gi.soundindex( swayFile.c_str() );
		}

		// Silence sway sound after 200ms has elapsed from animation start.
		if ( level.time >= ent->client->weaponState.animation.startTime + 200_ms ) {
			ent->client->weaponState.activeSound = 0;
		}

		// Fire hit trace once per swing when reaching or passing the sweet spot frame (+14).
		if ( ent->client->weaponState.animation.currentFrame >= ent->client->weaponState.animation.startFrame + 14 ) {
			if ( ent->client->weaponState.timers.lastSecondaryFire < ent->client->weaponState.animation.startTime ) {
				weapon_fists_secondary_fire( ent );
				ent->client->weaponState.timers.lastSecondaryFire = level.time;
			}
		}

		// Once punch animation completes, transition back to idle.
		if ( isDoneAnimating || level.time >= ent->client->weaponState.animation.endTime ) {
			ent->client->weaponState.activeSound = 0;
			SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_IDLE, fistsItemInfo.modeAnimations, false );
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
		// Once draw animation completes, transition to idle state so player can punch.
		if ( isDoneAnimating || level.time >= ent->client->weaponState.animation.endTime ) {
			ent->client->weaponState.activeSound = 0;
			SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_IDLE, fistsItemInfo.modeAnimations, false );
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
		// Failsafe: if holstering completed without a pending newweapon (e.g. cancelled switch), draw fists back up.
		if ( !ent->client->newweapon && ( isDoneAnimating || level.time >= ent->client->weaponState.animation.endTime ) ) {
			ent->client->weaponState.activeSound = 0;
			SVG_Player_Weapon_SwitchMode( ent, WEAPON_MODE_DRAWING, fistsItemInfo.modeAnimations, true );
		}
	}

	/**
	*	Process user input if idle, done animating, or explicitly requested.
	**/
	if ( ent->client->weaponState.mode == WEAPON_MODE_IDLE 
		|| isDoneAnimating 
		|| processUserInputOnly == true ) {
		Weapon_Fists_ProcessUserInput( ent );
	}
}