# Changelog

Every release of MiusPlayer. Both players need the same network version; the launcher keeps the mod up to date.

## 2.8.14 - 2026-12-24 (network 34 - plays with 2.8.9 to 2.8.13)
- Battles, fixed: the joining player's guns were without their crews when the battle began. While the players placed
  their units, the host's game put the joining player's guns where he had them but left the crews behind; when
  deployment ended they stood up to several hundred metres away, and from the first second on they walked across the
  map to their guns. It happened in skirmishes and in operation battles with the players on opposite sides, with every
  gun that has a crew around it (anti-tank guns, field guns, mortars) and however the units had been placed. The crews
  now stand by their guns from deployment on, in both games.
- Battles, fixed: the host's hits on anti-tank and field guns were never carried out in the joining
  player's game; the damage only came a moment later, with the gun's state. They are carried out like the hits on
  vehicles now. Only on Steam's current build of the game (27507235).
- The HOST needs this version for the crews, the joining player for the hits on guns: both should update.
- The crews: only on Steam's 2026 builds of the game. On the two 2024 builds nothing changes.

## 2.8.13 - 2026-12-23 (network 34 - plays with 2.8.9 to 2.8.12)
- Battles, fixed: the joining player's game could crash in a long battle (seen 37 minutes into an operation battle).
  With the units' states it took over the numbers of the host's particle effects - a wounded soldier's blood trail,
  breath and footprints, a vehicle's leaks and fuel fires, the dust and dirt of its wheels - and drew them through
  effects it did not have. Each game keeps its own now.
- The joining player needs this version for it; the host should update too, as his game takes over states of the
  joining player's units during deployment. Nothing else changes.

## 2.8.12 - 2026-12-23 (network 34 - plays with 2.8.9 to 2.8.11)
- Battles, fixed: the joining player's off-map artillery, called in with the support panel, never came. The panel
  calls the battery itself instead of giving an order, so the call stayed in the joining player's own game, and the
  host's game, which fires every side's off-map rounds, never heard of it. The call now goes to the host's game with
  its target, shells and delay, and that game fires the battery; both players see and hear every round. It works for
  strikes planned during deployment and for those called in the battle, paused or not, and so does calling one off.
  (Aircraft called in with the panel go the same way, but that has not been tried yet.)
- The joining player's support panel shows how his strikes stand in the host's game: being worked out, firing with so
  many shells left, over. In his own game a strike stopped after its first round and stayed on the panel as "firing"
  for the rest of the battle; those behind it never began, and after ten of them the panel took no more.
- BOTH players need 2.8.12 for it. With a host of 2.8.9 to 2.8.11 everything else plays as before and the strike still
  does not come: a line in the chat now says so, once in a battle, and the strike goes off the panel again. The same
  when the host's game cannot carry a call out.

## 2.8.11 - 2026-12-23 (network 34 - plays with 2.8.9 and 2.8.10)
Nothing changes in how a battle or an operation plays. The mod's code was gone over for faults that show only now and
then:
- Files are written whole or not at all: an operation's save (at the end of a turn with both players' moves, and when
  the host's map reaches the joining player), the battle about to be played, the ground files that come with it, a
  force picked with CHOOSE MY FORCE. A full disk used to leave half a file in the old one's place; now the old file
  stays, and the log says why.
- Windows counts the milliseconds since it was started and begins again at 0 after 49.7 days (a shutdown with "fast
  startup" does not end the count). Around that moment a turn could be waited for in vain, or the game take no clicks:
  the mod's waits no longer stop there.
- UPnP: when Windows cannot do it, the lobby says that the port has to be forwarded by hand - it went on saying
  "opening" for as long as the lobby was open.
- Joining: an address that is too long, or a port that is none, is answered with a message. The too long one closed
  the game or mp_join.exe. A battle on a map whose folder has a very long name no longer closes the joining game.
- The log names the place where a fault in the game's own data was caught and that step left out.
- Launcher: a file it replaces (the module, its list of installed files, its settings) stays in place until the new
  one is complete. It says when its settings cannot be read or saved, when the list of the mod's files could not be
  written, and when it cannot tell whether Steam has updated the game.

## 2.8.10 - 2026-12-22 (network 34 - plays with 2.8.9)
- Steam's new build (public-27507235, the default branch since 2026-12-19 and the beta branch since 2026-12-18) is
  supported. Without this version the mod stays off in an updated game. It takes the place of the beta of 2026-11-28
  (26986554), which Steam no longer serves; the default branch's build before it (26834468) and the two 2024 builds
  are supported as before. Both players need the same build of the game.
- Add-ons: 2.8.9's fix for players with other add-ons (DLC, Steam Workshop items) did nothing on the beta of
  2026-11-28; it works on the new build.
- Battles, fixed: in the joining player's game the crews of guns, mortars and machine guns could leave their weapons
  and wander off - in a player's battle the crews of his 122 mm howitzers and 82 mm mortars ran hundreds of metres,
  some into the enemy's lines - while in the host's game, which decides the battle, they stayed at their weapons. A
  crewman who leaves his place by his weapon (to fetch shells, to take cover from fire) is now shown where the host's
  game has him, so he comes back to his gun in both games - and a crew that carries or rolls its weapon along stays
  with it.
- Only the joining player's game changes and nothing on the wire: a player of 2.8.10 can play with one of 2.8.9 (the
  fix works when the JOINING player has 2.8.10).

## 2.8.9 - 2026-12-13 (network 34 - both players need 2.8.9)
- Battles, fixed: when the two players' games had other add-ons - a DLC one of them does not own, Steam Workshop
  items only one of them has subscribed to - the joining player saw little of the host's fight: no gunfire sounds,
  no tracers or smoke, units jittering while they aimed, vehicles jumping about. A game numbers its units, weapons,
  ammunition and models in the order its add-ons load, so with other add-ons the host's numbers meant other things
  in the joining game. The games now tell each other which add-ons they have, and a battle leaves out, in both
  games, those only one of them has: then both hold the same things and the battle shows right.
- The lobby names the add-ons only one of you has ("left out of the battle") - do not pick maps or units of those
  for a battle together. A battle whose games still differ says "ADD-ONS DIFFER" in the player panel's status line.
- Menus, the operational map and every battle without another player load all your add-ons as before.
- Network 34: a player of 2.8.9 cannot play with a player of 2.8.8 or older - both update (the launcher does it).
- Steam's beta branch moved on to a new build on 2026-12-11 (27298491): that one is not supported yet. Steam's
  default branch (26834468) and the two 2024 builds are; so is the beta of 2026-11-28 (26986554), which Steam no
  longer serves.

## 2.8.8 - 2026-12-03 (network 31)
- Steam's new beta (public_beta-26986554, on the beta branch since 2026-11-28) is supported. It takes the place of
  the beta of 2026-11-23 (26858192), which Steam no longer serves. Steam's default branch (26834468) and the two 2024
  builds are as they were. The launcher recognises the new beta and installs the mod there.
- Nothing changes on the wire (network 31): players of 2.8.5 to 2.8.8 can play together, each on the build his game
  has.
- Not tested in a game on the new beta before release.

## 2.8.7 - 2026-11-24 (network 31)
- Steam's new beta (public_beta-26858192, on the beta branch since 2026-11-23) is supported. Steam made the build of
  2026-11-21 (26834468) its default branch on 2026-11-22, so both are supported now: the mod knows four builds - the
  two 2026 ones and the two of 2024. The launcher recognises the new beta and installs the mod there.
- Nothing changes on the wire (network 31): players of 2.8.5, 2.8.6 and 2.8.7 can play together, each on the build
  his game has.

## 2.8.6 - 2026-11-24 (network 31)
- Fixed: the main menu's MULTIPLAYER entry was gone after the player had been in an operation and left it - until the
  game was started again (and F9 and Steam's "Join Game" waited for a main menu that never came). The mod read the
  operational map's view to tell the main menu from the map, and the game leaves that at the map's last view; it now
  reads the game's own mode (menus or operation). The entry also no longer shows over the operational map when the
  map is in another view than its first (it could, on a map the game had opened straight after a battle).
- Nothing changes on the wire (network 31): players of 2.8.5 and 2.8.6 can play together.

## 2.8.5 - 2026-11-24 (network 31)
- Fixed: in an operation the turn did not go on when both players had pressed end turn - the joining player's game
  sent his moves only while his map was in its first view (the roster), and the game switches the map to the battle
  groups' view by itself when a player gives an order. Every view of the map counts now. (In every release since
  2.0; fixed in the development version after 2.8.1, released now.)
- Fixed: the two 1980 Khuzestan operations (Susangerd, Iran / Iraq) could not be shared - the joining player got
  the host's side of the map, his own side's units were left to the computer and the end of the turn hung. The mod
  now finds the Iran / Iraq operation of the other side as it does the German / Soviet one.
- The player panel (bottom left) can be docked to a small circle, out of the way of the game's own panels along the
  bottom of the screen: its small round button (lower right) docks it, a click on the circle shows it again, and
  F11 does either. It stays docked in the next battle and the next time the game starts.
- Nothing changes on the wire (network 31); both players should update for the two operation fixes.

## 2.8.4 - 2026-11-21 (network 31)
- Steam's new beta build, public_beta-26834468 of 2026-11-21. 2.8.3 was made for public_beta-26779327, which Steam
  no longer serves, so 2.8.3 keeps multiplayer off on the new build. This release is 2.8.3 with the mod moved to the
  new build and nothing else. The launcher recognises the new build and installs the mod for it; players on the two
  2024 builds can keep playing with 2.8.3.

## 2.8.3 - 2026-11-19 (network 31)
- Steam's new beta build, public_beta-26779327 of 2026-11-19. Steam's beta has changed five times since 2.8.2
  (which was made for public_beta-26665733 - Steam no longer serves that one, nor the four after it), so 2.8.2
  keeps multiplayer off there. This release is 2.8.2 with the mod moved to the new build and the one fix below. The
  launcher recognises the new build and installs the mod for it; players on the two 2024 builds can keep playing
  with 2.8.2.
- Fixed, on Steam's beta: in the joining player's game soldiers stood frozen, or moved their limbs in jerks - one
  pose a second - even with the camera right on them. The game works a figure's pose out more seldom the farther
  the camera is from him, and the mod took that from the host's game along with the rest of a soldier's animation:
  it was the host's camera that counted, wherever it stood. Each game now goes by its own camera. (In every release
  before, on that beta. Nothing changes on the wire - the network version stays 31.)

## 2.8.2 - 2026-11-14 (network 31)
- Steam's new beta build, public_beta-26665733 (it replaced public_beta-26514238, which Steam no longer serves).
  The launcher recognises it and installs the mod for it; players on the other builds can keep playing with 2.8.1.

## 2.8.1 - 2026-11-09 (network 31)
- Fixed: guns and vehicles a player placed on the deployment screen could sink into the ground and be destroyed
  (or be thrown far away) once the battle had begun - in the host's game his units kept their wheels where they had
  stood before he moved them. Since 2.7.0; seen with anti-tank guns in a two-PC operation battle.
- Fixed: enemy soldiers that had just gone out of sight could move and animate in jerks (as if at 2 frames a second)
  on the joining player's screen - the host sent them as units nobody sees while his game still drew them. A unit
  now counts as seen for 20 s after the host's spotting last had it. (Since 2.8.0.)

## 2.8.0 - 2026-11-08 (network 31)
- Less traffic from the host in big battles (Stepanovka, 1280 units: 1.1 MB/s down to about 0.8 MB/s):
  - a moving unit is left out while the other game, running it on from what it last got, has it within a few centimetres;
  - in a versus battle, the host's units the other player has not spotted (not drawn in his game) move, change and
    animate less often on the wire until he spots them;
  - the full states of units standing still go every 1.6 s.
- The other player's soldiers are followed more smoothly: they travel with their real ground speed (far fewer shaking).
- The joining game spends less time on the other player's units (seats, conditions, animation).
- Joining an operation: the operational map (30-40 MB) arrives in about 20 s whatever the frame rate; before, it could
  take 50 s and the host's map went into its battle first - his battle stood at 97 % and the joining game waited for
  ever. If it happens all the same, the joining game now says so after 10 s.
- The player panel's status line and its Latency / FPS numbers change together, once a second.
- Fixed: the host's battle could crash a few seconds after a player connected (seen on Steam's 2026 beta).

## 2.7.1 - 2026-11-08 (network 30)
- Steam's new beta build, public_beta-26514238 (it replaced public_beta-26494568, which Steam no longer serves).

## 2.7.0 - 2026-11-08 (network 30)
- Big operation battles: units' movements take half the room on the wire; vehicles' wheels and tracks no longer jump
  when a state arrives; the other player's vehicles no longer shake in place or on the move; riders the host keeps
  on board stay seated.
- The player panel in the bottom-left corner replaces the line at the top of the screen: what is going on, Latency,
  FPS, what is being played ("Operation - Stepanovka - 1943"), and a click opens the list of players.
  Ctrl+Backspace hides it with the game's own interface.

## 2.6.0 - 2026-11-08 (network 29)
- Chat in a battle: Enter opens a line, Enter sends it to every player.
- The ping to the other game on screen.

## 2.5.0 - 2026-11-08 (network 28)
- Up to five players (the lobby's PLAYERS button).
- Poor connections: the host sends states only as fast as the line carries them.
- A connection lost in a battle is waited for up to 90 s, and the battle goes on where the host's game has it.
- Shorter lobby texts; faster.

## 2.4.0 - 2026-11-07 (network 27)
- A track breaking and its repair are the host's.

## 2.3.0 - 2026-11-07 (network 26)
- What each player sees of the enemy is the host's spotting.

## 2.2.1 - 2026-11-07
- Both players on the same side command the side's units (co-op orders were refused by the host).

## 2.2.0 - 2026-11-07
- The map's objects (houses, fences, trees) are damaged as the host's game has them.

## 2.1.0 - 2026-11-07 (network 24)
- Aim orders (sector, turn, fire at ground), who rides which vehicle, who holds the ground, running gear on Steam's
  2026 beta.

## 2.0.0 - 2026-11-07
- The game's Steam default and beta builds; a launcher that installs the mod and keeps it up to date; releases built
  by GitHub Actions.
