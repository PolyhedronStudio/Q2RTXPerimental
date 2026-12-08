/********************************************************************
*
*
*	SVGame: Game(Player like) Console Commands:
*
*
********************************************************************/
#include "svgame/svg_local.h"

#include "svgame/svg_chase.h"
#include "svgame/svg_combat.h"
#include "svgame/svg_trigger.h"
#include "svgame/svg_signalio.h"
#include "svgame/svg_utils.h"
#include "svgame/svg_weapons.h"

#include "svgame/entities/svg_item_edict.h"
#include "svgame/entities/svg_player_edict.h"

#include "svgame/player/svg_player_client.h"
#include "svgame/player/svg_player_hud.h"

#include "svgame/svg_lua_api.h"

#include "sharedgame/sg_means_of_death.h"
#include "sharedgame/sg_gamemode.h"
#include "sharedgame/sg_game_ui.h"

#include "svgame/svg_gamemode.h"
#include "svgame/gamemodes/svg_gm_basemode.h"


/**
*	@brief
**/
/**
*	@brief
**/
void SVG_Command_Lua_DumpStack( void ) {
    // Dump stack.
    SVG_Lua_DumpStack( SVG_Lua_GetState() );
}

void SVG_Command_Lua_ReloadMapScript( ) {
    std::string mapScriptName = level.mapname;
    // Dump stack.
    SVG_Lua_LoadMapScript( mapScriptName );
}


//=================================================================================
/**
*   @brief
**/
void SVG_Inventory_SelectNextItem( svg_base_edict_t *ent, int itflags );
/**
*   @brief
**/
void SVG_Inventory_SelectPrevItem( svg_base_edict_t *ent, int itflags );
/**
*   @brief  Validates current selected item, if invalid, moves to the next valid item.
**/
void SVG_Inventory_ValidateSelectedItem( svg_base_edict_t *ent );
//=================================================================================
/**
*   @brief  Give items to a client
**/
void SVG_Command_Give_f(svg_base_edict_t *ent)
{
    char        *name;
    const gitem_t     *it;
    int         index;
    int         i;
    bool        give_all;
    svg_item_edict_t     *it_ent;

    if ((deathmatch->value || coop->value) && !sv_cheats->value) {
        gi.cprintf(ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
        return;
    }

    name = gi.args();

    if (Q_stricmp(name, "all") == 0)
        give_all = true;
    else
        give_all = false;

    if (give_all || Q_stricmp(gi.argv(1), "health") == 0) {
        if (gi.argc() == 3)
            ent->health = atoi(gi.argv(2));
        else
            ent->health = ent->max_health;
        if (!give_all)
            return;
    }

    if (give_all || Q_stricmp(name, "weapons") == 0) {
        for (i = 0 ; i < game.num_items ; i++) {
            it = itemlist + i;
            if (!it->pickup)
                continue;
            if (!(it->flags & ITEM_FLAG_WEAPON))
                continue;
            ent->client->pers.inventory[i] += 1;
			if ( it->weapon_index > 0 && it->weapon_index < MAX_ITEMS && ent->client->pers.weapon_clip_ammo[ it->weapon_index ] <= 0 ) {
				ent->client->pers.weapon_clip_ammo[ it->weapon_index ] = it->clip_capacity;
			}
        }
        if (!give_all)
            return;
    }

    if (give_all || Q_stricmp(name, "ammo") == 0) {
        for (i = 0 ; i < game.num_items ; i++) {
            it = itemlist + i;
            if (!it->pickup)
                continue;
            if (!(it->flags & ITEM_FLAG_AMMO))
                continue;
            SVG_ItemAmmo_Add(ent, it, 1000);
        }
        if (!give_all)
            return;
    }

    //if (give_all || Q_stricmp(name, "armor") == 0) {
    //    gitem_armor_t   *info;

    //    it = SVG_Item_FindByPickupName("Jacket Armor");
    //    ent->client->pers.inventory[ITEM_INDEX(it)] = 0;

    //    it = SVG_Item_FindByPickupName("Combat Armor");
    //    ent->client->pers.inventory[ITEM_INDEX(it)] = 0;

    //    it = SVG_Item_FindByPickupName("Body Armor");
    //    info = (gitem_armor_t *)it->info;
    //    ent->client->pers.inventory[ITEM_INDEX(it)] = info->max_count;

    //    if (!give_all)
    //        return;
    //}

    //if (give_all || Q_stricmp(name, "Power Shield") == 0) {
    //    it = SVG_Item_FindByPickupName("Power Shield");
    //    it_ent = SVG_AllocateEdict();
    //    it_ent->classname = it->classname;
    //    SVG_Item_Spawn(it_ent, it);
    //    Touch_Item(it_ent, ent, NULL, NULL);
    //    if (it_ent->inUse)
    //        SVG_FreeEdict(it_ent);

    //    if (!give_all)
    //        return;
    //}

    if (give_all) {
        for (i = 0 ; i < game.num_items ; i++) {
            it = itemlist + i;
            if (!it->pickup)
                continue;
            if (it->flags & (ITEM_FLAG_ARMOR | ITEM_FLAG_WEAPON | ITEM_FLAG_AMMO))
                continue;
            ent->client->pers.inventory[i] = 1;
        }
        return;
    }

	it = SVG_Item_FindByClassName( name );
	if ( !it ) {
		it = SVG_Item_FindByPickupName( name );
	}
	if ( !it ) {
		name = gi.argv( 1 );
		it = SVG_Item_FindByClassName( name );
		if ( !it ) {
			it = SVG_Item_FindByPickupName( name );
		}
		if ( !it ) {
			gi.cprintf( ent, PRINT_HIGH, "unknown item\n" );
			return;
		}
	}

    if (!it->pickup) {
        gi.cprintf(ent, PRINT_HIGH, "non-pickup item\n");
        return;
    }

    index = ITEM_INDEX(it);

    if (it->flags & ITEM_FLAG_AMMO) {
        if (gi.argc() == 3)
            ent->client->pers.inventory[index] = atoi(gi.argv(2));
        else
            ent->client->pers.inventory[index] += it->quantity;
    } else {
        it_ent = g_edict_pool.AllocateNextFreeEdict<svg_item_edict_t>( it->classname );
        //SVG_Item_Spawn(it_ent, it);
        it_ent->DispatchSpawnCallback(); //Touch_Item(it_ent, ent, NULL, NULL);
		it_ent->DispatchTouchCallback( ent, NULL, NULL );
        if ( it_ent->inUse ) {
            SVG_FreeEdict( it_ent );
        }
    }
}

/**
*   @brief  Sets client to godmode
*   @note   argv(0) god
**/
void SVG_Command_God_f(svg_base_edict_t *ent)
{
    if ((deathmatch->value || coop->value) && !sv_cheats->value) {
        gi.cprintf(ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
        return;
    }

    ent->flags = static_cast<entity_flags_t>( ent->flags ^ FL_GODMODE );
    if (!(ent->flags & FL_GODMODE))
        gi.cprintf(ent, PRINT_HIGH, "godmode OFF\n");
    else
        gi.cprintf(ent, PRINT_HIGH, "godmode ON\n");
}

/**
*   @brief  Sets client health to value of argv(1).
**/
void SVG_Command_SetHealth_f( svg_base_edict_t *ent ) {
    if ( !ent || !ent->inUse || !ent->client || !ent->GetTypeInfo()->IsSubClassType<svg_player_edict_t>( false ) ) {
        gi.cprintf( ent, PRINT_HIGH, "You must be a player to use this command.\n" );
        return;
    }    
    if ( /*( deathmatch->value || coop->value ) && */!sv_cheats->value ) {
        gi.cprintf(ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
        return;
	}
	ent->health = atoi( gi.argv( 1 ) );
}
/**
*   @brief  Sets client health to value of argv(1).
**/
void SVG_Command_SetArmor_f( svg_base_edict_t *ent ) {
    if ( !ent || !ent->inUse || !ent->client || !ent->GetTypeInfo()->IsSubClassType<svg_player_edict_t>( false ) ) {
        gi.cprintf( ent, PRINT_HIGH, "You must be a player to use this command.\n" );
        return;
    }
    if ( /*( deathmatch->value || coop->value ) &&*/ !sv_cheats->value ) {
        gi.cprintf( ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n" );
        return;
    }
    svg_player_edict_t *playerEntity = static_cast<svg_player_edict_t *>( ent );
    playerEntity->armor = atoi(gi.argv(1));
}
/**
*   @brief  Sets client to notarget
*   @note   argv(0) notarget
**/
void SVG_Command_Notarget_f(svg_base_edict_t *ent)
{
    if (/*(deathmatch->value || coop->value) &&*/ !sv_cheats->value) {
        gi.cprintf(ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
        return;
    }

    ent->flags = static_cast<entity_flags_t>( ent->flags ^ FL_NOTARGET );
    if (!(ent->flags & FL_NOTARGET))
        gi.cprintf(ent, PRINT_HIGH, "notarget OFF\n");
    else
        gi.cprintf(ent, PRINT_HIGH, "notarget ON\n");
}

/**
*   @brief  Toggles NoClipping
*   @note   argv(0) noclip
**/
void SVG_Command_Noclip_f(svg_base_edict_t *ent)
{
    if (/*(deathmatch->value || coop->value) &&*/ !sv_cheats->value) {
        gi.cprintf(ent, PRINT_HIGH, "You must run the server with '+set cheats 1' to enable this command.\n");
        return;
    }

    if (ent->movetype == MOVETYPE_NOCLIP) {
        ent->movetype = MOVETYPE_WALK;
        gi.cprintf(ent, PRINT_HIGH, "noclip OFF\n");
    } else {
        ent->movetype = MOVETYPE_NOCLIP;
        gi.cprintf(ent, PRINT_HIGH, "noclip ON\n");
    }
}


/**
*	@brief	Use an inventory item or select a weapon for active use.
*	@param	ent	Entity (player client) invoking the command.
*	@note	Resolves items by classname (e.g. "weapon_pistol", "weapon_fists")
*			as well as user-facing pickup name (e.g. "Pistol", "Fists", "Combat Pistol").
**/
void SVG_Command_UseItem_f( svg_base_edict_t *ent ) {
	/**
	*	Sanity checks: ensure entity and client state are valid.
	**/
	// Check if entity and client pointers are valid.
	if ( !ent || !ent->client ) {
		return;
	}

	// If no argument was passed to the command, exit early.
	if ( gi.argc() < 2 ) {
		return;
	}

	/**
	*	Item Resolution:
	*	1) Check argv(1) by classname (e.g. "weapon_pistol").
	*	2) Check argv(1) by pickup name (e.g. "Pistol").
	*	3) Check cleaned full args by classname and pickup name for unquoted multi-word strings.
	**/
	// Retrieve the primary argument token.
	const char *name = gi.argv( 1 );
	// Attempt lookup by classname first.
	const gitem_t *it = SVG_Item_FindByClassName( name );
	// Fall back to pickup name if classname lookup fails.
	if ( !it ) {
		it = SVG_Item_FindByPickupName( name );
	}

	// If still not found and raw args exist, strip surrounding quotes and leading spaces.
	if ( !it && gi.args() && *gi.args() ) {
		const char *cleanArgs = COM_StripQuotes( gi.args() );
		// Skip leading spaces or tabs in raw arguments string.
		while ( *cleanArgs == ' ' || *cleanArgs == '\t' ) {
			cleanArgs++;
		}
		// Attempt lookup with cleaned argument string.
		if ( *cleanArgs != '\0' ) {
			it = SVG_Item_FindByClassName( cleanArgs );
			if ( !it ) {
				it = SVG_Item_FindByPickupName( cleanArgs );
			}
		}
	}

	/**
	*	Validate item lookup result and usability.
	**/
	// Check if item was recognized.
	if ( !it ) {
		gi.cprintf( ent, PRINT_HIGH, "unknown item: %s\n", name ? name : "" );
		return;
	}
	// Verify that the item has a valid use callback.
	if ( !it->use ) {
		gi.cprintf( ent, PRINT_HIGH, "Item is not usable.\n" );
		return;
	}

	/**
	*	Verify inventory ownership.
	*	Fists (melee) are innate and always available to the player;
	*	other weapons and items require an inventory count greater than zero.
	**/
	const int32_t index = ITEM_INDEX( it );
	const bool isFists = ( ( it->flags & ITEM_FLAG_WEAPON ) && ( it->weapon_index == WEAP_FISTS ) );
	// Check if the player owns this item in inventory.
	if ( !isFists && ( index <= 0 || index >= MAX_ITEMS || ent->client->pers.inventory[ index ] <= 0 ) ) {
		gi.cprintf( ent, PRINT_HIGH, "Out of item: %s\n", it->pickup_name ? it->pickup_name : ( it->classname ? it->classname : "" ) );
		return;
	}

	gi.dprintf( "%s: WE ARE USING %s\n", __func__, it->classname ? it->classname : "unknown" );
	// Dispatch the item use callback.
	it->use( ent, it );
}


/**
*	@brief	Drop an inventory item from player possession into the game world.
*	@param	ent	Entity (player client) invoking the drop command.
**/
void SVG_Command_Drop_f( svg_base_edict_t *ent ) {
	/**
	*	Sanity checks: ensure entity and client state are valid.
	**/
	// Check if entity and client pointers are valid.
	if ( !ent || !ent->client ) {
		return;
	}

	// If no argument was passed to the command, exit early.
	if ( gi.argc() < 2 ) {
		return;
	}

	/**
	*	Item Resolution: check classname and pickup name.
	**/
	// Retrieve the primary argument token.
	const char *name = gi.argv( 1 );
	// Attempt lookup by classname first.
	const gitem_t *it = SVG_Item_FindByClassName( name );
	// Fall back to pickup name if classname lookup fails.
	if ( !it ) {
		it = SVG_Item_FindByPickupName( name );
	}

	// If still not found and raw args exist, strip surrounding quotes and leading spaces.
	if ( !it && gi.args() && *gi.args() ) {
		const char *cleanArgs = COM_StripQuotes( gi.args() );
		// Skip leading spaces or tabs in raw arguments string.
		while ( *cleanArgs == ' ' || *cleanArgs == '\t' ) {
			cleanArgs++;
		}
		// Attempt lookup with cleaned argument string.
		if ( *cleanArgs != '\0' ) {
			it = SVG_Item_FindByClassName( cleanArgs );
			if ( !it ) {
				it = SVG_Item_FindByPickupName( cleanArgs );
			}
		}
	}

	/**
	*	Validate item lookup result and droppability.
	**/
	// Check if item was recognized.
	if ( !it ) {
		gi.cprintf( ent, PRINT_HIGH, "unknown item: %s\n", name ? name : "" );
		return;
	}
	// Verify that the item has a valid drop callback.
	if ( !it->drop ) {
		gi.cprintf( ent, PRINT_HIGH, "Item is not dropable.\n" );
		return;
	}

	/**
	*	Verify inventory ownership before dropping.
	**/
	const int32_t index = ITEM_INDEX( it );
	// Check if the player owns this item in inventory.
	if ( index <= 0 || index >= MAX_ITEMS || !ent->client->pers.inventory[ index ] ) {
		gi.cprintf( ent, PRINT_HIGH, "Out of item: %s\n", it->pickup_name ? it->pickup_name : ( it->classname ? it->classname : "" ) );
		return;
	}

	// Dispatch the item drop callback.
	it->drop( ent, it );
}

#if 0
/*
=================
SVG_Command_Inven_f
=================
*/
void SVG_Command_Inven_f(svg_base_edict_t *ent)
{
    int         i;
    svg_client_t   *cl;

    cl = ent->client;

    cl->showscores = false;
    cl->showhelp = false;

    if (cl->showinventory) {
        cl->showinventory = false;
        return;
    }

    cl->showinventory = true;

    gi.WriteUint8(svc_inventory);
    for (i = 0 ; i < MAX_ITEMS ; i++) {
        gi.WriteIntBase128(cl->pers.inventory[i]);
    }
    gi.unicast(ent, true);
}


/*
=================
SVG_Command_InvUseSelectedItem_f
=================
*/
void SVG_Command_InvUseSelectedItem_f(svg_base_edict_t *ent)
{
    gitem_t     *it;

    SVG_Inventory_ValidateSelectedItem(ent);

    if (ent->client->pers.selected_item == -1) {
        gi.cprintf(ent, PRINT_HIGH, "No item to use.\n");
        return;
    }

    it = &itemlist[ent->client->pers.selected_item];
    if (!it->use) {
        gi.cprintf(ent, PRINT_HIGH, "Item is not usable.\n");
        return;
    }
    it->use(ent, it);
}
#endif

/*
=================
SVG_Command_WeapPrev_f
=================
*/
void SVG_Command_WeapPrev_f(svg_base_edict_t *ent)
{
    svg_client_t   *cl;
    int         i, index;
    gitem_t     *it;
    int         selected_weapon;

    cl = ent->client;

    // No weapon active.
    if ( !cl->pers.weapon ) {
        return;
    }

    const bool canChangeMode = ( ent->client->weaponState.canChangeMode || ent->client->weaponState.mode == WEAPON_MODE_IDLE );
    if ( !canChangeMode ) {
        return;
    }

    selected_weapon = ITEM_INDEX(cl->pers.weapon);

    // scan  for the next valid one
    for (i = 1 ; i <= MAX_ITEMS ; i++) {
        index = (selected_weapon + i) % MAX_ITEMS;
        if (!cl->pers.inventory[index])
            continue;
        it = &itemlist[index];
        if (!it->use)
            continue;
        if (!(it->flags & ITEM_FLAG_WEAPON))
            continue;
        it->use(ent, it);
        if (cl->pers.weapon == it || cl->newweapon == it)
            return; // successful
    }
}

/*
=================
SVG_Command_WeapNext_f
=================
*/
void SVG_Command_WeapNext_f(svg_base_edict_t *ent)
{
    svg_client_t   *cl;
    int         i, index;
    gitem_t     *it;
    int         selected_weapon;

    cl = ent->client;

    // No weapon active.
    if ( !cl->pers.weapon ) {
        return;
    }

    const bool canChangeMode = ( ent->client->weaponState.canChangeMode || ent->client->weaponState.mode == WEAPON_MODE_IDLE );
    if ( !canChangeMode ) {
		return;
	}

    selected_weapon = ITEM_INDEX(cl->pers.weapon);

    // scan  for the next valid one
    for (i = 1 ; i <= MAX_ITEMS ; i++) {
        index = (selected_weapon + MAX_ITEMS - i) % MAX_ITEMS;
        if (!cl->pers.inventory[index])
            continue;
        it = &itemlist[index];
        if (!it->use)
            continue;
        if (!(it->flags & ITEM_FLAG_WEAPON))
            continue;
        it->use(ent, it);
        if (cl->pers.weapon == it || cl->newweapon == it)
            return; // successful
    }
}

/*
=================
SVG_Command_WeapLast_f
=================
*/
void SVG_Command_WeapLast_f(svg_base_edict_t *ent)
{
    svg_client_t   *cl;
    int         index;
    gitem_t     *it;

    cl = ent->client;

    if (!cl->pers.weapon || !cl->pers.lastweapon)
        return;

    index = ITEM_INDEX(cl->pers.lastweapon);
    if (!cl->pers.inventory[index])
        return;
    it = &itemlist[index];
    if (!it->use)
        return;
    if (!(it->flags & ITEM_FLAG_WEAPON))
        return;
    it->use(ent, it);
}

/*
=================
SVG_Command_WeapFlare_f
=================
*/
void SVG_Command_WeapFlare_f(svg_base_edict_t* ent) {
    svg_client_t *cl = ent->client;
    if (cl->pers.weapon && strcmp(cl->pers.weapon->pickup_name, "Flare Gun") == 0) {
        SVG_Command_WeapLast_f(ent);
    } else {
        const gitem_t *it = SVG_Item_FindByPickupName("Flare Gun");
        it->use(ent, it);
    }
}

/*
=================
SVG_Command_InvDrop_f
=================
*/
void SVG_Command_InvDrop_f(svg_base_edict_t *ent) {
    gitem_t     *it;

    SVG_Inventory_ValidateSelectedItem(ent);

    if (ent->client->pers.selected_item == -1) {
        gi.cprintf(ent, PRINT_HIGH, "No item to drop.\n");
        return;
    }

    it = &itemlist[ent->client->pers.selected_item];
    if (!it->drop) {
        gi.cprintf(ent, PRINT_HIGH, "Item is not dropable.\n");
        return;
    }
    it->drop(ent, it);
}

/*
=================
SVG_Command_Kill_f
=================
*/
void SVG_Command_Kill_f(svg_base_edict_t *ent)
{
    if ((level.time - ent->client->respawn_time) < 5_sec)
        return;
    ent->flags = static_cast<entity_flags_t>( ent->flags & ~FL_GODMODE );
    ent->health = 0;
    ent->meansOfDeath = MEANS_OF_DEATH_SUICIDE;
    //player_die(ent, ent, ent, 100000, ent->s.origin);
    ent->DispatchDieCallback( ent, ent, 100000, &ent->s.origin );
}

int PlayerSort(void const *a, void const *b)
{
    int     anum, bnum;

    anum = *(int *)a;
    bnum = *(int *)b;

    anum = game.clients[anum].ps.stats[STAT_FRAGS];
    bnum = game.clients[bnum].ps.stats[STAT_FRAGS];

    if (anum < bnum)
        return -1;
    if (anum > bnum)
        return 1;
    return 0;
}

/*
=================
SVG_Command_Players_f
=================
*/
void SVG_Command_Players_f(svg_base_edict_t *ent)
{
    int     i;
    int     count;
    char    small[64];
    char    large[1280];
    int     index[256];

    count = 0;
    for (i = 0 ; i < maxclients->value ; i++)
        if (game.clients[i].pers.connected) {
            index[count] = i;
            count++;
        }

    // sort by frags
    qsort(index, count, sizeof(index[0]), PlayerSort);

    // print information
    large[0] = 0;

    for (i = 0 ; i < count ; i++) {
        Q_snprintf(small, sizeof(small), "%3i %s\n",
                   game.clients[index[i]].ps.stats[STAT_FRAGS],
                   game.clients[index[i]].pers.netname);
        if (strlen(small) + strlen(large) > sizeof(large) - 100) {
            // can't print all of them in one packet
            strcat(large, "...\n");
            break;
        }
        strcat(large, small);
    }

    gi.cprintf(ent, PRINT_HIGH, "%s\n%i players\n", large, count);
}


static bool FloodProtect(svg_base_edict_t *ent)
{
	int     i;
	//svg_base_edict_t *other;
	//char    text[ 2048 ];
	svg_client_t *cl;

	if ( flood_msgs->value ) {
		cl = ent->client;

		if ( level.time < cl->flood_locktill ) {
			gi.cprintf( ent, PRINT_HIGH, "You can't talk for %d more seconds\n",
					   (int)( cl->flood_locktill - level.time ).Seconds<int32_t>( ) );
			return true;
		}
		i = cl->flood_whenhead - flood_msgs->value + 1;
        if ( i < 0 ) {
            i = ( sizeof( cl->flood_when ) / sizeof( cl->flood_when[ 0 ] ) ) + i;
        }
        if ( i >= q_countof( cl->flood_when ) ) {
            i = 0;
        }
		if ( cl->flood_when[ i ] &&
			level.time - cl->flood_when[ i ] < QMTime::FromSeconds( flood_persecond->value ) ) {
			cl->flood_locktill = level.time + QMTime::FromSeconds( flood_waitdelay->value );
			gi.cprintf(
				ent, PRINT_CHAT, "Flood protection:  You can't talk for %d seconds.\n",
					   (int)flood_waitdelay->value );
			return true;
		}
		cl->flood_whenhead = ( cl->flood_whenhead + 1 ) %
			( sizeof( cl->flood_when ) / sizeof( cl->flood_when[ 0 ] ) );
		cl->flood_when[ cl->flood_whenhead ] = level.time;
	}
    return false;
}

/*
==================
SVG_Command_Say_f
==================
*/
void SVG_Command_Say_f(svg_base_edict_t *ent, bool team, bool arg0)
{
    int     j;
    svg_base_edict_t *other;
    char    text[2048];

    if (gi.argc() < 2 && !arg0)
        return;

    if (FloodProtect(ent))
        return;

    if (!((int)(dmflags->value) & (DF_MODELTEAMS | DF_SKINTEAMS)))
        team = false;

    if (team)
        Q_snprintf(text, sizeof(text), "(%s): ", ent->client->pers.netname);
    else
        Q_snprintf(text, sizeof(text), "%s: ", ent->client->pers.netname);

    if (arg0) {
        strcat(text, gi.argv(0));
        strcat(text, " ");
        strcat(text, gi.args());
    } else {
        Q_strlcat(text, COM_StripQuotes(gi.args()), sizeof(text));
    }

    // don't let text be too long for malicious reasons
    if (strlen(text) > 150)
        text[150] = 0;

    strcat(text, "\n");

    if (dedicated->value)
        gi.cprintf(NULL, PRINT_CHAT, "%s", text);

    for (j = 1; j <= game.maxclients; j++) {
        other = g_edict_pool.EdictForNumber( j );//&g_edicts[j];
        if ( !other->inUse ) {
            continue;
        }
        if ( !other->client ) {
            continue;
        }
        if ( team ) {
            if ( !SVG_OnSameTeam( ent, other ) ) {
                continue;
            }
        }
        gi.cprintf(other, PRINT_CHAT, "%s", text);
    }
}

/**
*   @brief  Enable scoreboard streaming and publish the scoreboard menu id through STAT_LAYOUTS.
**/
static void SVG_Command_ScoreShow_f( svg_base_edict_t *ent ) {
    // Hide inventory and help layout screens while the scoreboard is active.
    ent->client->showinventory = false;
    ent->client->showhelp = false;

    if ( !game.mode->IsMultiplayer() ) {
        return;
    }

    // Ignore repeated open requests while the key is held.
    if ( ent->client->showscores ) {
        return;
    }

    // Mark the scoreboard as active so per-frame stat/layout updates can keep advertising it.
    ent->client->showscores = true;
    // Send one immediate reliable snapshot so the scoreboard has initial data as soon as it appears.
    SVG_HUD_DeathmatchScoreboardMessage( ent, ent->enemy, true );
}

/**
*   @brief  Disable scoreboard streaming and clear the scoreboard menu id from STAT_LAYOUTS.
**/
static void SVG_Command_ScoreHide_f( svg_base_edict_t *ent ) {
    if ( !ent->client->showscores ) {
        return;
    }

    ent->client->showscores = false;
}

/**
*   @brief  Legacy scoreboard toggle command kept for compatibility with existing scripts/configs.
**/
void SVG_Command_Score_f( svg_base_edict_t *ent ) {
    if ( ent->client->showscores ) {
        SVG_Command_ScoreHide_f( ent );
    } else {
        SVG_Command_ScoreShow_f( ent );
    }
}

/**
*	@brief	Display the player list with connect time, ping, score, and name.
**/
void SVG_Command_PlayerList_f(svg_base_edict_t *ent)
{
    int i;
    char st[80];
    char text[1400];
    svg_base_edict_t *e2;

    // connect time, ping, score, name
    *text = 0;
    for (i = 0, e2 = g_edict_pool.EdictForNumber( 1 ); i < maxclients->value; i++, e2 = g_edict_pool.EdictForNumber( i + 1 ) ) {
        if (!e2->inUse)
            continue;

        Q_snprintf(st, sizeof(st), "%02ld:%02ld %4d %3d %s%s\n",
                   (level.frameNumber - e2->client->resp.enterframe) / 600,
                   //((level.frameNumber - e2->client->resp.enterframe) % 600) / 10,
				   ( ( level.frameNumber - e2->client->resp.enterframe ) % 600 ) / BASE_FRAMERATE,
                   e2->client->ping,
                   e2->client->resp.score,
                   e2->client->pers.netname,
                   e2->client->resp.spectator ? " (spectator)" : "");
        if (strlen(text) + strlen(st) > sizeof(text) - 50) {
            if (strlen(text) < sizeof(text) - 12)
                strcat(text, "And more...\n");
            gi.cprintf(ent, PRINT_HIGH, "%s", text);
            return;
        }
        strcat(text, st);
    }
    gi.cprintf(ent, PRINT_HIGH, "%s", text);
}

/**
*	@brief	Opens up the MicroUI GameUI menu that matches the given menu name.
*	@note	If the menu name is not recognized, prints an error message to the client if possible,
*			otherwise prints it to all connected clients.
**/
void SVG_Command_MGUI_f( svg_base_edict_t *ent ) {
	#if 0
	// Only allow in multiplayer.
	if ( !game.mode->IsMultiplayer() ) {
		return;
	}
	#endif

	// Require a menu name argument.
	if ( gi.argc() < 2 ) {
		gi.cprintf( ent, PRINT_HIGH, "Usage: mgui <menu name>\n" );
		return;
	}

	// Get the cmd menu name argument.
	const char *menuName = gi.argv( 1 );

	// Compare it against the menus we want to support.
	//if ( Q_stricmp( menuName, "main" ) == 0 ) {
	//	SVG_HUD_OpenMenu( ent, "main" );
	//} else if ( Q_stricmp( menuName, "team" ) == 0 ) {
	if ( Q_stricmp( menuName, "team" ) == 0 ) {
		SVG_GameUI_OpenMenu( ent, sg_game_ui_menu_id::TEAM );
	//} else if ( Q_stricmp( menuName, "class" ) == 0 ) {
	//	SVG_HUD_OpenMenu( ent, "class" );
	//} else if ( Q_stricmp( menuName, "loadout" ) == 0 ) {
	//	SVG_HUD_OpenMenu( ent, "loadout" );
	} else {
		gi.cprintf( ent, PRINT_HIGH, "Unknown menu name: %s\n", menuName );
	}

	//SVG_HUD_OpenMenu( ent, "main" );
}

/*
=================
ClientCommand
=================
*/
void SVG_Client_Command( svg_base_edict_t *ent ) {
    char *cmd;

    if ( !ent->client )
        return;     // not fully in game yet

    cmd = gi.argv( 0 );

	//
	//	Core:
	//
    if ( Q_stricmp( cmd, "players" ) == 0 ) {
        SVG_Command_Players_f( ent );
        return;
    }
    if ( Q_stricmp( cmd, "say" ) == 0 ) {
        SVG_Command_Say_f( ent, false, false );
        return;
    }
    if ( Q_stricmp( cmd, "say_team" ) == 0 ) {
        SVG_Command_Say_f( ent, true, false );
        return;
    }
    if ( Q_stricmp( cmd, "score" ) == 0 ) {
        SVG_Command_Score_f( ent );
        return;
    }
    if ( Q_stricmp( cmd, "+score" ) == 0 ) {
        SVG_Command_ScoreShow_f( ent );
        return;
    }
    if ( Q_stricmp( cmd, "-score" ) == 0 ) {
        SVG_Command_ScoreHide_f( ent );
        return;
    }

	//
	//	GameUI:
	//
	if ( Q_stricmp( cmd, "mgui" ) == 0 ) {
		SVG_Command_MGUI_f( ent );
		return;
	}

	//
	// Don't allow any other commands while in intermission.
	//
	//
    if ( level.intermissionState.engagedFrameNumber ) {
        return;
    }

    //
    // Inventory & Weapon Selection:
    //
    if ( Q_stricmp( cmd, "useitem" ) == 0 ||
         Q_stricmp( cmd, "+useitem" ) == 0 ||
         Q_stricmp( cmd, "use" ) == 0 ||
         Q_stricmp( cmd, "+use" ) == 0 ) {
        SVG_Command_UseItem_f( ent );
    } else if ( Q_stricmp( cmd, "-useitem" ) == 0 ||
                Q_stricmp( cmd, "-use" ) == 0 ) {
        // Button release stubs: consume client-side keyup events so they never fall through to chat.
        return;
    } else if ( Q_stricmp( cmd, "drop" ) == 0 ) {
        SVG_Command_Drop_f( ent );
    #if 0
    }
    if ( Q_stricmp( cmd, "inven" ) == 0 ) {
        SVG_Command_Inven_f( ent );
    } else if ( Q_stricmp( cmd, "invnext" ) == 0 ) {
        SVG_Inventory_SelectNextItem( ent, -1 );
    } else if ( Q_stricmp( cmd, "invprev" ) == 0 ) {
        SVG_Inventory_SelectPrevItem( ent, -1 );
    } else if ( Q_stricmp( cmd, "invnextw" ) == 0 ) {
        SVG_Inventory_SelectNextItem( ent, ITEM_FLAG_WEAPON );
    } else if ( Q_stricmp( cmd, "invprevw" ) == 0 ) {
        SVG_Inventory_SelectPrevItem( ent, ITEM_FLAG_WEAPON );
    } else if ( Q_stricmp( cmd, "invuse" ) == 0 ) {
        SVG_Command_InvUseSelectedItem_f( ent );
    } else if ( Q_stricmp( cmd, "invdrop" ) == 0 ) {
        SVG_Command_InvDrop_f( ent );
    #endif
    } else if ( Q_stricmp( cmd, "weapprev" ) == 0 ) {
        SVG_Command_WeapPrev_f( ent );
    } else if ( Q_stricmp( cmd, "weapnext" ) == 0 ) {
        SVG_Command_WeapNext_f( ent );
    } else if ( Q_stricmp( cmd, "weaplast" ) == 0 ) {
        SVG_Command_WeapLast_f( ent );
    //
    // 'Cheats':
    //
    } else if ( Q_stricmp( cmd, "give" ) == 0 ) {
        SVG_Command_Give_f( ent );
    } else if ( Q_stricmp( cmd, "god" ) == 0 ) {
        SVG_Command_God_f( ent );
    } else if ( Q_stricmp( cmd, "notarget" ) == 0 ) {
        SVG_Command_Notarget_f( ent );
    } else if ( Q_stricmp( cmd, "noclip" ) == 0 ) {
        SVG_Command_Noclip_f( ent );
    // <Q2RTXP>: For HUD debugging.
    } else if ( Q_stricmp( cmd, "sethealth" ) == 0 ) {
        SVG_Command_SetHealth_f( ent );
    } else if ( Q_stricmp( cmd, "setarmor" ) == 0 ) {
        SVG_Command_SetArmor_f( ent );
    //
    // Lua:
    // 
    } else if ( Q_stricmp( cmd, "lua_dumpstack" ) == 0 ) {
        SVG_Command_Lua_DumpStack();
    } else if ( Q_stricmp( cmd, "lua_reload_mapscript" ) == 0 ) {
        SVG_Command_Lua_ReloadMapScript();
    //
    // Other:
    //
    } else if ( Q_stricmp( cmd, "kill" ) == 0 ) {
        SVG_Command_Kill_f( ent );
    } else if ( Q_stricmp( cmd, "playerlist" ) == 0 ) {
        SVG_Command_PlayerList_f( ent );
    } else if ( Q_stricmp( cmd, "weapflare" ) == 0 ) {
        SVG_Command_WeapFlare_f( ent );
    //
    // Anything that doesn't match a command will be a chat.
    //
    } else {
        SVG_Command_Say_f( ent, false, true );
    }
}

