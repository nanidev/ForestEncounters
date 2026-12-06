# Changelog

## 0.2.0

**Forest detection**
- New option to turn the tree check on or off. When on, only spots with enough trees around them count as woods. When off, every spot counts as woods.
- Flee flocks now lift from the nearest suitable tree instead of open ground.
- Gunfire flocks start from the nearest tree to the shooter.

**Carrion crows**
- Circles are smaller and less regular, with random drift and jitter so they no longer form a perfect ring.
- Three circle styles. The server picks one for each flock.
- Flock height is adjustable, with some random variation.
- Optional spacing: a kill near a live circle extends that circle instead of starting another.
- Birds that have settled no longer lift off again while a player stays in the area. The player must leave and come back to trigger it.
- Fixed: a player who is already close when an animal dies no longer sets off a scatter.

## 0.1.0

- Initial release.
