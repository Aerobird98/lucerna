"""Everyone there is by the names the game has for them: (figure of a pose, the poses it stands in, those it moves by, those it
strikes by, and by its name what else it has poses of its own for: to "fall" and "asleep", which are otherwise worked out from how it
stands, or a move it makes)."""

import basilisk
import bat
import bear
import blobs
import boar
import centipede
import cerberus
import cook
import crayfish
import crows
import dragon
import eel
import fish
import gnoll
import goblin
import hero
import jackal
import knocker
import lynx
import mandrake
import moth
import newt
import rat
import revenant
import scholar
import shade
import spider
import trapper
import troll
import vampire
import viper
from beast import eater


def kin(tool, cloth):
    return lambda p: goblin.goblin(p, tool, cloth), goblin.IDLE, goblin.WALK, goblin.ATTACK.get(tool, goblin.HIT)


def bloat(kind, fam, gas):
    return lambda p: blobs.bloat(p, fam, gas, kind), blobs.BLOAT_IDLE, blobs.BLOAT_MOVE, blobs.BLOAT_BURST


def swimmer(**colours):
    return lambda p: eel.eel(p, **colours), eel.IDLE, eel.SWIM, eel.STRIKE


BREEDS = {
    "hero": (lambda p: hero.hero(p, weapon=None), hero.IDLE, hero.WALK, hero.SLASH),  # its gear is laid over it
    "rat": (eater(rat.rat), rat.IDLE, rat.MOVE, rat.BITE, dict(eating=rat.EATS)),
    "jackal": (eater(jackal.jackal), jackal.IDLE, jackal.RUN, jackal.BITE, dict(eating=jackal.EATS)),
    "bat": (bat.bat, bat.FLY, bat.MOVE, bat.BITE, dict(asleep=bat.ASLEEP)),
    "bat-down": (bat.grounded, bat.GROUND, bat.CRAWL, bat.SNAP),
    "goblin": kin("club", ("dusk", 0.9)),
    "shaman": kin("staff", ("plum", 1.2)),
    "fireeater": (*kin("torch", ("rust", 1.6)), dict(flames=goblin.FLAMES)),
    "mage": kin("orb", ("plum", 2.6)),
    "archer": kin("bow", ("gold", 2.0)),
    "thief": kin("dagger", ("slate", 1.2)),
    "scullion": (cook.cook, cook.IDLE, cook.WALK, cook.THROW),
    "gnoll": (gnoll.gnoll, gnoll.IDLE, gnoll.WALK, gnoll.STAB),
    "gnollquack": (lambda p: gnoll.gnoll(p, "hoar", "plum", True), gnoll.IDLE, gnoll.WALK, gnoll.SHAKE),
    "troll": (troll.troll, troll.IDLE, troll.WALK, troll.HIT),
    "marshtroll": (lambda p: troll.troll(p, "marsh", "plum"), troll.IDLE, troll.WALK, troll.HIT),
    "bear": (eater(bear.bear), bear.IDLE, bear.WALK, bear.STRIKE, dict(asleep=bear.ASLEEP, roar=bear.ROAR, eating=bear.EATS)),
    "boar": (eater(boar.boar), boar.IDLE, boar.WALK, boar.STRIKE, dict(asleep=boar.ASLEEP, eating=boar.EATS)),
    "crayfish": (crayfish.crayfish, crayfish.IDLE, crayfish.WALK, crayfish.GRIP, dict(fall=crayfish.FALL, asleep=crayfish.ASLEEP)),
    "viper": (viper.viper, viper.IDLE, viper.MOVE, viper.STRIKE, dict(fall=viper.FALL, asleep=viper.ASLEEP)),
    "mandrake": (mandrake.mandrake, mandrake.IDLE, mandrake.HOP, mandrake.SCREAM, dict(asleep=mandrake.ASLEEP, scream=mandrake.SCREAM)),
    "lynx": (eater(lynx.lynx), lynx.IDLE, lynx.RUN, lynx.STRIKE, dict(asleep=lynx.ASLEEP, eating=lynx.EATS)),
    "basilisk": (basilisk.basilisk, basilisk.IDLE, basilisk.WALK, basilisk.STRIKE, dict(gaze=basilisk.GAZE)),
    "moth": (moth.moth, moth.FLY, moth.MOVE, moth.BITE, dict(fall=moth.FALL, asleep=moth.ASLEEP)),
    "moth-down": (moth.moth, moth.GROUND, moth.CRAWL, moth.SNAP),
    "revenant": (revenant.revenant, revenant.IDLE, revenant.WALK, revenant.GRASP),
    "vampire": (vampire.vampire, vampire.IDLE, vampire.GLIDE, vampire.OPEN, dict(gloom=vampire.GLOOM)),
    "newt": (newt.newt, newt.IDLE, newt.WALK, newt.STRIKE, dict(listening=newt.LISTENS)),
    "trapper": (trapper.trapper, trapper.IDLE, trapper.WALK, trapper.HIT, dict(trap=trapper.LAY)),
    "scholar": (scholar.scholar, scholar.IDLE, scholar.WALK, scholar.CAST, dict(storm=scholar.CAST)),
    "cerberus": (eater(cerberus.cerberus), cerberus.IDLE, cerberus.WALK, cerberus.BITE, dict(bay=cerberus.BAY, eating=cerberus.EATS, calm=cerberus.SATED)),
    "knocker": (knocker.knocker, knocker.IDLE, knocker.IDLE, knocker.KNOCK, dict(knock=knocker.KNOCK)),
    "dragon": (dragon.dragon, dragon.IDLE, dragon.WALK, dragon.BITE, dict(asleep=dragon.ASLEEP, inferno=dragon.FLAMES)),
    "crows": (crows.crows, crows.IDLE, crows.FLY, crows.FLY, dict(fall=crows.FALL, asleep=crows.ASLEEP)),
    "spider": (spider.spider, spider.IDLE, spider.MOVE, spider.STRIKE, dict(fall=spider.FALL, asleep=spider.ASLEEP)),
    "centipede": (centipede.centipede, centipede.IDLE, centipede.MOVE, centipede.STRIKE, dict(fall=centipede.FALL, asleep=centipede.ASLEEP)),
    "fireelemental": (blobs.fire, blobs.FIRE_IDLE, blobs.FIRE_MOVE, blobs.FIRE_LASH),
    "acidmound": (blobs.acid, blobs.ACID_IDLE, blobs.ACID_MOVE, blobs.ACID_SLAM),
    "eel": swimmer(),
    "electriceel": swimmer(body="dusk", ends="dusk", fin="gold", spark="gold"),
    "piranha": (fish.piranha, fish.IDLE, fish.SWIM, fish.BITE),
    "fish": (fish.school, fish.ROUND, fish.DART, fish.DART, dict(fall=fish.DEAD, asleep=fish.ROUND[:1])),
    "bloat": bloat("caustic", "acid", "acid"),
    "giddy": bloat("giddy", "plum", "gold"),
    "marsh": bloat("marsh", "marsh", "rust"),
    "spore": bloat("spore", "dusk", "plum"),
    "smokeshade": (lambda p: shade.shade(p, "slate", True), shade.IDLE, shade.MOVE, shade.CLAW),
    "shade": (shade.shade, shade.IDLE, shade.MOVE, shade.CLAW),
}
# Of those met by the dozen no two need look alike: the coats each has besides its own, as families in the place of those it is made
# with, and that of the "patches" on it.
COATS = {
    "rat": ({}, dict(bone="umber"), dict(bone="soot"), dict(bone="hoar", patches="soot")),
    "jackal": ({}, dict(rust="dun"), dict(rust="ash"), dict(rust="dun", patches="soot")),
    "bat": ({}, dict(dusk="umber", plum="wine"), dict(dusk="ash", plum="lead"), dict(dusk="soot", patches="hoar")),
    "goblin": ({}, dict(moss="olive"), dict(moss="mould"), dict(patches="marsh")),
    "gnoll": ({}, dict(gold="umber"), dict(gold="ash"), dict(gold="dun", patches="umber")),
    "revenant": ({}, dict(soot="umber"), dict(hoar="lead"), dict(soot="ash")),
}
# Those with no legs to fall off spread as they die.
MELTS = ("fireelemental", "acidmound", "eel", "electriceel", "bloat", "giddy", "marsh", "spore", "smokeshade", "shade")
