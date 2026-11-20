/*
===========================================================================
Copyright (C) 1999-2005 Id Software, Inc.

This file is part of Quake III Arena source code.

Quake III Arena source code is free software; you can redistribute it
and/or modify it under the terms of the GNU General Public License as
published by the Free Software Foundation; either version 2 of the License,
or (at your option) any later version.

Quake III Arena source code is distributed in the hope that it will be
useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with Quake III Arena source code; if not, write to the Free Software
Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA  02110-1301  USA
===========================================================================
*/
//
#include "g_local.h"
#include "g_spawn.h"

static void InitTrigger(gentity_t *self) {
	if (!VectorCompare(self->s.angles, vec3_origin))
		G_SetMovedir(self->s.angles, self->movedir);

	trap_SetBrushModel(self, self->model);
	self->r.contents = CONTENTS_TRIGGER; // replaces the -1 from trap_SetBrushModel
	self->r.svFlags = SVF_NOCLIENT;
}

/*QUAKED trigger_breathzone (0 .5 .5) ?
Shows breath puffs while a player's bounds touch this brush.
*/
void SP_trigger_breathzone(gentity_t *self) {
	if (!self->model || self->model[0] != '*') {
		Com_Printf("trigger_breathzone without a brush model\n");
		G_FreeEntity(self);
		return;
	}

	InitTrigger(self);
	trap_LinkEntity(self);
	self->chain = level.breathZones;
	level.breathZones = self;
}

void G_UpdateBreathZone(gentity_t *ent) {
	gentity_t *zone;
	vec3_t mins, maxs;

	ent->client->ps.eFlags &= ~EF_BREATHZONE;
	if (ent->health <= 0 || ent->client->noclip) {
		return;
	}

	VectorAdd(ent->client->ps.origin, ent->r.mins, mins);
	VectorAdd(ent->client->ps.origin, ent->r.maxs, maxs);
	for (zone = level.breathZones; zone; zone = zone->chain) {
		if (BoundsIntersect(mins, maxs, zone->r.absmin, zone->r.absmax) && trap_EntityContact(mins, maxs, zone)) {
			ent->client->ps.eFlags |= EF_BREATHZONE;
			return;
		}
	}
}

// the wait time has passed, so set back up for another activation
static void multi_wait(gentity_t *ent) {
	ent->nextthink = 0;
}

// the trigger was just activated
// ent->activator should be set to the activator so it can be held through a delay
// so wait for the delay time before firing
static void multi_trigger(gentity_t *ent, gentity_t *activator) {
	ent->activator = activator;
	if (ent->nextthink) {
		return; // can't retrigger until the wait is over
	}

	if (activator->client) {
		if ((ent->spawnflags & 1) && activator->client->sess.sessionTeam != TEAM_RED) {
			return;
		}
		if ((ent->spawnflags & 2) && activator->client->sess.sessionTeam != TEAM_BLUE) {
			return;
		}
	}

	G_UseTargets(ent, ent->activator);

	if (ent->wait > 0) {
		ent->think = multi_wait;
		ent->nextthink = level.time + (ent->wait + ent->random * crandom()) * 1000;
	} else {
		// we can't just remove (self) here, because this is a touch function
		// called while looping through area links...
		ent->touch = NULL;
		ent->nextthink = level.time + FRAMETIME;
		ent->think = G_FreeEntity;
	}
}

static void Use_Multi(gentity_t *ent, gentity_t *other, gentity_t *activator) {
	multi_trigger(ent, activator);
}

static void Touch_Multi(gentity_t *self, gentity_t *other, trace_t *trace) {
	if (!other->client) {
		return;
	}
	multi_trigger(self, other);
}

/*QUAKED trigger_multiple (.5 .5 .5) ?
"wait" : Seconds between triggerings, 0.5 default, -1 = one time only.
"random"	wait variance, default is 0
Variable sized repeatable trigger.  Must be targeted at one or more entities.
so, the basic time between firing is a random time between
(wait - random) and (wait + random)
*/
void SP_trigger_multiple(gentity_t *ent) {
	G_SpawnFloat("wait", "0.5", &ent->wait);
	G_SpawnFloat("random", "0", &ent->random);

	if (ent->random >= ent->wait && ent->wait >= 0) {
		ent->random = ent->wait - FRAMETIME;
		Com_Printf("trigger_multiple has random >= wait\n");
	}

	ent->touch = Touch_Multi;
	ent->use = Use_Multi;

	InitTrigger(ent);
	trap_LinkEntity(ent);
}

/*
==============================================================================

trigger_always

==============================================================================
*/

static void trigger_always_think(gentity_t *ent) {
	G_UseTargets(ent, ent);
	G_FreeEntity(ent);
}

/*QUAKED trigger_always (.5 .5 .5) (-8 -8 -8) (8 8 8)
This trigger will always fire.  It is activated by the world.
*/
void SP_trigger_always(gentity_t *ent) {
	// we must have some delay to make sure our use targets are present
	ent->nextthink = level.time + 300;
	ent->think = trigger_always_think;
}

/*
==============================================================================

trigger_push

==============================================================================
*/

static void trigger_push_touch(gentity_t *self, gentity_t *other, trace_t *trace) {

	if (!other->client) {
		return;
	}

	BG_TouchJumpPad(&other->client->ps, &self->s);
}

/*
=================
AimAtTarget

Calculate origin2 so the target apogee will be hit
=================
*/
static void AimAtTarget(gentity_t *self) {
	gentity_t *ent;
	vec3_t origin;
	float height, gravity, time, forward;
	float dist;

	VectorAdd(self->r.absmin, self->r.absmax, origin);
	VectorScale(origin, 0.5, origin);

	ent = G_PickTarget(self->target);
	if (!ent) {
		G_FreeEntity(self);
		return;
	}

	height = ent->s.origin[2] - origin[2];
	gravity = g_gravity.value;
	time = sqrt(height / (.5 * gravity));
	if (!time) {
		G_FreeEntity(self);
		return;
	}

	// set s.origin2 to the push velocity
	VectorSubtract(ent->s.origin, origin, self->s.origin2);
	self->s.origin2[2] = 0;
	dist = VectorNormalize(self->s.origin2);

	forward = dist / time;
	VectorScale(self->s.origin2, forward, self->s.origin2);

	self->s.origin2[2] = time * gravity;
}

/*QUAKED trigger_push (.5 .5 .5) ?
Must point at a target_position, which will be the apex of the leap.
This will be client side predicted, unlike target_push
*/
void SP_trigger_push(gentity_t *self) {
	InitTrigger(self);

	// unlike other triggers, we need to send this one to the client
	self->r.svFlags &= ~SVF_NOCLIENT;

	// make sure the client precaches this sound
	G_SoundIndex("sound/world/triggers/push");

	self->s.eType = ET_PUSH_TRIGGER;
	self->touch = trigger_push_touch;
	self->think = AimAtTarget;
	self->nextthink = level.time + FRAMETIME;
	trap_LinkEntity(self);
}

static void Use_target_push(gentity_t *self, gentity_t *other, gentity_t *activator) {
	if (!activator->client) {
		return;
	}

	if (activator->client->ps.pm_type != PM_NORMAL) {
		return;
	}

	VectorCopy(self->s.origin2, activator->client->ps.velocity);

	// play fly sound every 1.5 seconds
	if (activator->fly_sound_debounce_time < level.time) {
		activator->fly_sound_debounce_time = level.time + 1500;
		G_Sound(activator, CHAN_AUTO, self->noise_index);
	}
}

/*QUAKED target_push (.5 .5 .5) (-8 -8 -8) (8 8 8) bouncepad
Pushes the activator in the direction.of angle, or towards a target apex.
"speed"		defaults to 1000
if "bouncepad", play bounce noise instead of windfly
*/
void SP_target_push(gentity_t *self) {
	if (!self->speed) {
		self->speed = 1000;
	}
	G_SetMovedir(self->s.angles, self->s.origin2);
	VectorScale(self->s.origin2, self->speed, self->s.origin2);

	self->noise_index = G_SoundIndex("sound/world/triggers/push");

	if (self->target) {
		VectorCopy(self->s.origin, self->r.absmin);
		VectorCopy(self->s.origin, self->r.absmax);
		self->think = AimAtTarget;
		self->nextthink = level.time + FRAMETIME;
	}
	self->use = Use_target_push;
}

/*
==============================================================================

trigger_teleport

==============================================================================
*/

qboolean G_CanTouchTeleporter(const gentity_t *teleporter, const gentity_t *player) {
	const gclient_t *client = player->client;
	qboolean spectator;

	if (!client || client->ps.pm_type == PM_DEAD || client->ps.stats[STAT_HEALTH] <= 0) {
		return qfalse;
	}
	spectator = client->sess.sessionTeam == TEAM_SPECTATOR || LPSDeadSpec(client);
	if ((teleporter->spawnflags & TELEPORT_SPECTATORS_ONLY) && !spectator) {
		return qfalse;
	}
	if (teleporter->spawnflags & TELEPORT_ENTER_SPRAYROOM) {
		return IsSyc() && (spectator || client->ps.ammo[WP_SPRAYPISTOL] > 0);
	}
	return qtrue;
}

static void trigger_teleporter_touch(gentity_t *self, gentity_t *other, trace_t *trace) {
	gentity_t *dest;

	if (!G_CanTouchTeleporter(self, other)) {
		return;
	}

	if ((other->client->sess.sessionTeam != TEAM_SPECTATOR) && !LPSDeadSpec(other->client)) {
		// sprayroom teleporter in
		if (self->spawnflags & TELEPORT_ENTER_SPRAYROOM) {
			other->client->logocounter = 0;

			other->client->sprayroomleavetime = ((level.maxsprayroomtime * 1000) + level.time);
			other->client->sprayroomsoundflags = 0;
			other->client->ps.stats[STAT_SPRAYROOMSECS] = (level.maxsprayroomtime + 1);

			if (other->client->ps.weaponstate == WEAPON_CHARGING) {
				other->client->ps.weaponstate = WEAPON_READY;
				other->client->ps.weaponTime = 0;
			}
			G_ForceClientWeapon(other->client, WP_SPRAYPISTOL, qfalse);
			G_BackupPowerups(other->client);
		}
		// sprayroom teleporter out
		else if (self->spawnflags & 0x4) {
			other->client->ps.stats[STAT_SPRAYROOMSECS] = 0;
			G_RestoreClientLastWeapon(other->client, qfalse);

			G_RestorePowerups(other->client);
		}
	}

	dest = G_PickTarget(self->target);
	if (!dest) {
		Com_Printf("Couldn't find teleporter destination\n");
		return;
	}

	TeleportPlayer(other, dest->s.origin, dest->s.angles);
}

/*QUAKED trigger_teleport (.5 .5 .5) ? SPECTATORS_ONLY ENTER_SPRAYROOM LEAVE_SPRAYROOM
Allows client side prediction of teleportation events.
Must point at a target_position, which will be the teleport destination.

If spectator is set, only spectators can use this teleport
Spectator teleporters are not normally placed in the editor, but are created
automatically near doors to allow spectators to move through them
*/
void SP_trigger_teleport(gentity_t *self) {
	InitTrigger(self);

	// unlike other triggers, we need to send this one to the client
	// unless is a spectator trigger
	if (self->spawnflags & TELEPORT_SPECTATORS_ONLY) {
		self->r.svFlags |= SVF_NOCLIENT;
	} else {
		self->r.svFlags &= ~SVF_NOCLIENT;
	}

	// Mark as sprayroom teleporter if ENTER_SPRAYROOM is set.
	// Used for clientside prediction etc.
	if (self->spawnflags & TELEPORT_ENTER_SPRAYROOM) {
		self->s.generic1 = SPRAYROOM_CONSTANT;
		self->s.origin2[0] = (self->r.absmin[0] + self->r.absmax[0]) * 0.5f;
		self->s.origin2[1] = (self->r.absmin[1] + self->r.absmax[1]) * 0.5f;
		self->s.origin2[2] = (self->r.absmin[2] + self->r.absmax[2]) * 0.5f;
		level.sr_tele = self;
	}

	else if (self->spawnflags & TELEPORT_LEAVE_SPRAYROOM) {
		level.sr_teleout = self;
	}

	// make sure the client precaches this sound
	G_SoundIndex("sound/world/triggers/push");

	self->s.eType = ET_TELEPORT_TRIGGER;
	self->touch = trigger_teleporter_touch;

	trap_LinkEntity(self);
}

/*
==============================================================================

trigger_hurt

==============================================================================
*/

/*QUAKED trigger_hurt (.5 .5 .5) ? START_OFF - SILENT NO_PROTECTION SLOW
Any entity that touches this will be hurt.
It does dmg points of damage each server frame
Targeting the trigger will toggle its on / off state.

SILENT			suppresses playing the sound
SLOW			changes the damage rate to once per second
NO_PROTECTION	*nothing* stops the damage

"dmg"			default 5 (whole numbers only)

*/
static void hurt_use(gentity_t *self, gentity_t *other, gentity_t *activator) {
	if (self->r.linked) {
		trap_UnlinkEntity(self);
	} else {
		trap_LinkEntity(self);
	}
}

static void hurt_touch(gentity_t *self, gentity_t *other, trace_t *trace) {
	int dflags;

	if (!other->takedamage) {
		return;
	}

	if (self->timestamp > level.time) {
		return;
	}

	if (self->spawnflags & 16) {
		self->timestamp = level.time + 1000;
	} else {
		self->timestamp = level.time + FRAMETIME;
	}

	// play sound
	if (!(self->spawnflags & 4)) {
		G_Sound(other, CHAN_AUTO, self->noise_index);
	}

	if (self->spawnflags & 8)
		dflags = DAMAGE_NO_PROTECTION;
	else
		dflags = 0;
	G_Damage(other, self, self, NULL, NULL, self->damage, dflags, MOD_TRIGGER_HURT);
}

void SP_trigger_hurt(gentity_t *self) {
	InitTrigger(self);

	self->noise_index = G_SoundIndex("sound/world/triggers/hurt");
	self->touch = hurt_touch;

	if (!self->damage) {
		self->damage = 5;
	}

	self->r.contents = CONTENTS_TRIGGER;

	self->use = hurt_use;

	// link in to the world if starting active
	if (self->spawnflags & 1) {
		trap_UnlinkEntity(self);
	} else {
		trap_LinkEntity(self);
	}
}

/*
==============================================================================

timer

==============================================================================
*/

/*QUAKED func_timer (0.3 0.1 0.6) (-8 -8 -8) (8 8 8) START_ON
This should be renamed trigger_timer...
Repeatedly fires its targets.
Can be turned on or off by using.

"wait"			base time between triggering all targets, default is 1
"random"		wait variance, default is 0
so, the basic time between firing is a random time between
(wait - random) and (wait + random)

*/
static void func_timer_think(gentity_t *self) {
	G_UseTargets(self, self->activator);
	// set time before next firing
	self->nextthink = level.time + 1000 * (self->wait + crandom() * self->random);
}

static void func_timer_use(gentity_t *self, gentity_t *other, gentity_t *activator) {
	self->activator = activator;

	// if on, turn it off
	if (self->nextthink) {
		self->nextthink = 0;
		return;
	}

	// turn it on
	func_timer_think(self);
}

void SP_func_timer(gentity_t *self) {
	G_SpawnFloat("random", "1", &self->random);
	G_SpawnFloat("wait", "1", &self->wait);

	self->use = func_timer_use;
	self->think = func_timer_think;

	if (self->random >= self->wait) {
		self->random = self->wait - FRAMETIME;
		Com_Printf("func_timer at %s has random >= wait\n", vtos(self->s.origin));
	}

	if (self->spawnflags & 1) {
		self->nextthink = level.time + FRAMETIME;
		self->activator = self;
	}

	self->r.svFlags = SVF_NOCLIENT;
}

/*
==============================================================================

trigger_balloonzone

  self->target_ent->teamTime	=> delay-timer for anti-laging
  self->teamTime				=> old BB timer (time when a team started an action)

  the timevalues in teamTime[...] aren't always relative to level.time (some codeparts use it as +/- counter around 0)

==============================================================================
*/
#define BALLOON_THINKTIME 100
#define BALLOON_TOUCHDELAY 500
#define BALLOON_POINTTIME 6000

static void TouchBalloonzone(gentity_t *self, gentity_t *other, trace_t *trace) {
	int team, timer;

	if (!other->client) {
		return;
	}

	team = ((other->client->sess.sessionTeam == TEAM_RED) ? 0 : 1);

	// set balloontime for the client hud
	timer = self->teamTime[team];
	if (!timer) {
		timer = level.time;
	}

	if (self->target_ent->s.frame) {
		if ((team + 1) == self->target_ent->s.generic1) {
			other->client->ps.stats[STAT_BALLOONTIME] = self->target_ent->s.frame;
		} else {
			other->client->ps.stats[STAT_BALLOONTIME] = (-0.011f * (level.time - timer) / self->wait);
		}
	} else {
		other->client->ps.stats[STAT_BALLOONTIME] = (-0.011f * (level.time - timer));
	}

	// remember touch
	if (other->client->sess.sessionTeam == TEAM_RED) {
		self->teamMask |= BT_RED;
	} else if (other->client->sess.sessionTeam == TEAM_BLUE) {
		self->teamMask |= BT_BLUE;
	}

	//#@070329: some delay ... i think there isn't always a touch-call (with lagging clients)
	self->target_ent->teamTime[team] = level.time;

	if (other->client->balloonTime + BALLOON_TOUCHDELAY < level.time) {
		other->client->balloonFirstTouchTime = level.time;
	}

	other->client->balloonEnt = self;
	other->client->balloonTime = level.time;
}

static int BalloonScore(void) {
	int team, i;

	// FIXME: Is this check really neccessary?
	if (!level.numBalloons) {
		return 0;
	}

	team = level.balloonState[0];
	for (i = 1; i < level.numBalloons; i++) {
		if (level.balloonState[i] != team) {
			return 1;
		}
	}

	// every balloon captured => double points
	return 2;
}

qboolean IsPlayerAtBalloon(int clientNum, const gentity_t *balloon) {
	return (((level.clients[clientNum].balloonTime + BALLOON_TOUCHDELAY) > level.time) &&
			(level.clients[clientNum].balloonEnt == balloon));
}

static int NumPlayersAtBalloon(const gentity_t *balloon, team_t team) {
	int i, count = 0;

	for (i = 0; i < level.maxclients; i++) {
		if ((level.clients[i].sess.sessionTeam == team) && (IsPlayerAtBalloon(i, balloon))) {
			count++;
		}
	}

	return count;
}

static int FirstPlayerAtBalloon(const gentity_t *balloon, team_t team) {
	int i;
	int clientNum = -1;
	int clientBalloonTime = INT_MAX;

	for (i = 0; i < level.maxclients; i++) {
		if (level.clients[i].sess.sessionTeam != team) {
			continue;
		}
		if (!IsPlayerAtBalloon(i, balloon)) {
			continue;
		}
		if (clientBalloonTime > level.clients[i].balloonFirstTouchTime) {
			clientBalloonTime = level.clients[i].balloonFirstTouchTime;
			clientNum = i;
		}
	}

	return clientNum;
}

static void AddCaptureBalloonScores(const gentity_t *balloon, team_t team) {
	const int firstAtBalloon = FirstPlayerAtBalloon(balloon, team);
	int i;

	if (firstAtBalloon != -1) {
		Com_DPrintf("First player at balloon: %s\n", level.clients[firstAtBalloon].pers.netname);
	}

	for (i = 0; i < level.maxclients; i++) {
		if (level.clients[i].sess.sessionTeam == team && IsPlayerAtBalloon(i, balloon)) {
			gentity_t *ent = (g_entities + i);

			if (i == firstAtBalloon) {
				// the first player at balloon receives capture award
				AddScore(ent, balloon->target_ent->s.origin, BB_CAPTURE_BONUS, SCORE_BONUS_CAPTURE_S);
				ent->client->ps.persistant[PERS_CAPTURES]++;
				// add the sprite over the player's head
				SetAward(ent->client, AWARD_CAP);
			} else {
				// all other players at balloon receive assist award (WatchPad)
				AddScore(ent, balloon->target_ent->s.origin, BB_ASSIST_BONUS, SCORE_BONUS_ASSIST_CAPTURE_S);
				ent->client->ps.persistant[PERS_WATCHPAD_COUNT]++;
				// add the sprite over the player's head
				SetAward(ent->client, AWARD_WATCHPAD);
			}
		}
	}
}

static void AddCounterBalloonScores(gentity_t *balloon, team_t team) {
	int i;

	for (i = 0; i < level.maxclients; i++) {
		if ((level.clients[i].sess.sessionTeam == team) && (IsPlayerAtBalloon(i, balloon))) {
			gentity_t *ent = (g_entities + i);

			// all players at balloon receive counter points
			AddScore(ent, balloon->target_ent->s.origin, BB_COUNTER_BONUS, SCORE_BONUS_COUNTER_S);
		}
	}
}

#define BALLOON_FULLY_RAISED_FRAME 11

static void ThinkBalloonzone(gentity_t *self) {
	//"(team == 0) ? TEAM_RED : TEAM_BLUE" => ! in this code red=0, blue=1 ! (unlike TEAM_RED(1), TEAM_BLUE(2) from
	//team_t)
	// FIXME: Remove that offset team uglyness or at least make it readable!!1!
	const char *msg;
	if (!self->message) {
		msg = "Balloon";
	} else {
		msg = self->message;
	}

	if (self->target_ent->s.frame) {
		// get teams
		int team = (self->target_ent->s.generic1 - 1);
		int opponent = (team ^ 1);
		team_t tteam = (team + 1);

		// capturing
		if ((self->target_ent->s.frame < BALLOON_FULLY_RAISED_FRAME) && (self->teamMask & (1 << team)) && !(self->teamMask & (1 << opponent))) {
			int numPlayers = NumPlayersAtBalloon(self, tteam);
			if (numPlayers <= 0) {
				numPlayers = 1; //... so, we must not check this later
			}

			self->teamTime[team] += (BALLOON_THINKTIME * numPlayers);
			self->target_ent->s.frame = (1 + self->teamTime[team] / (100 * self->speed));

			if (self->target_ent->s.frame >= BALLOON_FULLY_RAISED_FRAME) {
				// captured
				self->last_move_time = 0;
				self->teamTime[team] = 0;
				G_SetBalloonCaptured(self->count, tteam, qtrue);
				trap_SetConfigstring(CS_BALLOONS, level.balloonState);

				// TODO: Give more points for capturing than for owning?
				//       Need to test balance!
				AddTeamScore(self->s.pos.trBase, tteam, (BalloonScore() * 2), SCORE_BONUS_CAPTURE_S);
				AddCaptureBalloonScores(self, tteam);

				trap_SendServerCommand(-1, va("mp \"%s captured by %s Team\"", msg, TeamName(tteam)));
			}
		}

		// balloon is fully raised
		if (self->target_ent->s.frame >= BALLOON_FULLY_RAISED_FRAME) {
			// animate
			self->last_move_time += BALLOON_THINKTIME;
			if (self->last_move_time >= (700 * self->speed)) {
				self->last_move_time -= (700 * self->speed);
			}
			self->target_ent->s.frame = (BALLOON_FULLY_RAISED_FRAME + self->last_move_time / (100 * self->speed));

			// give points
			if (!level.intermissiontime) {
				self->teamTime[team] += BALLOON_THINKTIME;
				while (self->teamTime[team] >= BALLOON_POINTTIME) {
					self->teamTime[team] -= BALLOON_POINTTIME;

					AddTeamScore(self->s.pos.trBase, tteam, (BalloonScore() * 2), SCORE_BONUS_CAPTURE_TEAM_S);
				}
			}
		}

		// countering capture
		if (self->teamMask & (1 << opponent)) {
			int numPlayers = NumPlayersAtBalloon(self, tteam);
			if (numPlayers <= 0) {
				numPlayers = 1; //... so, we must not check this later
			}

			if (!self->teamTime[opponent]) {
				self->teamTime[opponent] = level.time;
			}
			// FIXME: If some players come "later", they will also be calculated for the full time.
			else if (level.time > (self->teamTime[opponent] + (self->wait * 1000 / numPlayers))) {
				// countered
				self->teamTime[0] = 0;
				self->teamTime[1] = 0;
				self->target_ent->s.frame = 0;
				level.balloonState[self->count] = '0';
				trap_SetConfigstring(CS_BALLOONS, level.balloonState);
				AddCounterBalloonScores(self, OtherTeam(tteam));

				trap_SendServerCommand(-1, va("mp \"%s destroyed by %s Team\"", msg, TeamName(OtherTeam(tteam))));
			}
		} else {
			self->teamTime[opponent] = 0;
		}
	} else {
		if ((self->teamMask & BT_RED) && (self->teamMask & BT_BLUE)) {
			// reset timer if both teams are trying to capture
			self->teamTime[0] = 0;
			self->teamTime[1] = 0;
		} else {
			int team;
			for (team = 0; team < 2; team++) {
				const team_t tteam = (team + 1);
				if (self->teamMask & (1 << team)) {
					// start capture timer or test for capture
					if (!self->teamTime[team]) {
						self->teamTime[team] = level.time;
					} else if (level.time > (self->teamTime[team] + 1000)) {
						self->teamTime[team] = 0;
						self->teamTime[team ^ 1] = level.time;
						self->target_ent->s.generic1 = tteam;
						self->target_ent->s.frame = 1;
						G_SetBalloonCaptured(self->count, tteam, qfalse);
						trap_SetConfigstring(CS_BALLOONS, level.balloonState);

						trap_SendServerCommand(-1, va("mp \"%s under attack by %s Team\"", msg, TeamName(team + 1)));
					}
				} else {
					self->teamTime[team] = 0;
				}
			}
		}
	}

	// prepare next think

	//#@070329: some delay ... i think there isn't always a touch-call (with lagging clients)
	// "TEAM_RED ? 0 : 1" @ teamTime[...]
	if ((self->target_ent->teamTime[0] + BALLOON_TOUCHDELAY) < level.time) {
		self->teamMask &= ~BT_RED;
	}
	if ((self->target_ent->teamTime[1] + BALLOON_TOUCHDELAY) < level.time) {
		self->teamMask &= ~BT_BLUE;
	}

	self->nextthink = (level.time + BALLOON_THINKTIME);
}

/*QUAKED trigger_balloonzone (1 0 1) ?
Zone used for the BigBalloon gametype.

"wait"  seconds until a capture is countered
"speed" seconds until the balloon is captured
*/
void SP_trigger_balloonzone(gentity_t *ent) {
	// check gametype
	if (g_gametype.integer != GT_BALLOON) {
		return;
	}

	// find target
	ent->target_ent = G_PickTarget(ent->target);
	if (!ent->target_ent) {
		Com_Printf("trigger_balloonzone without target ignored\n");
		return;
	}

	// add it to the list
	if (level.numBalloons >= MAX_BALLOONS) {
		Com_Printf("trigger_balloonzone ignored - too many balloons");
		return;
	}
	ent->count = level.numBalloons;
	level.balloonState[level.numBalloons++] = '0';
	level.balloonState[level.numBalloons] = 0;
	trap_SetConfigstring(CS_BALLOONS, level.balloonState);

	// init
	ent->touch = TouchBalloonzone;
	ent->think = ThinkBalloonzone;
	ent->nextthink = (level.time + BALLOON_THINKTIME);
	InitTrigger(ent);
	trap_LinkEntity(ent);

	// set defaults
	if (ent->wait < 0.1f) {
		ent->wait = 5.0f;
	}
	if (ent->speed < 0.1f) {
		ent->speed = 10.0f;
	}
	ent->target_ent->s.time = (ent->speed * 1000);
}

#define FITEM_BAMBAMS 1
#define FITEM_BOOMIES 2
// TODO: Implement all items/powerups and holdables?
static void trigger_forbiddenitems_touch(gentity_t *self, gentity_t *other, trace_t *trace) {
	if (other && other->client) {
		if (self->spawnflags & FITEM_BAMBAMS) {
			other->client->ps.stats[STAT_FORBIDDENITEMS] |= (1 << HI_BAMBAM);
		}
		if (self->spawnflags & FITEM_BOOMIES) {
			other->client->ps.stats[STAT_FORBIDDENITEMS] |= (1 << HI_BOOMIES);
		}
	}
}

/*QUAKED trigger_forbiddenitems (0 .5 .5) ? ITEM_BAMBAMS ITEM_BOOMIES
Usage of items can be restricted inside this brush.
*/
void SP_trigger_forbiddenitems(gentity_t *self) {
	InitTrigger(self);

	self->touch = trigger_forbiddenitems_touch;

	trap_LinkEntity(self);
}

/*QUAKED trigger_exit (1 0 1) ?
Players trigger an Intermission, if they touch it
*/
void LogExit(const char *string); // implemented in g_main.c

static void trigger_exit_touch(gentity_t *self, gentity_t *other, trace_t *trace) {
	if (other && other->client && !(other->r.svFlags & SVF_BOT)) {
		LogExit("touched trigger_exit.");
		level.intermissionQueued =
			level.time - INTERMISSION_DELAY_TIME; // NOTE: on trigger we want to exit faster (on limit-hit there is a
												  // delay) ... and the LogExit wont work if it is called on every touch
												  // (overwrites because it always resets level.intermissionQueued)
	}
}

void SP_trigger_exit(gentity_t *self) {
	InitTrigger(self);

	self->touch = trigger_exit_touch;
}
