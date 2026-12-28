#!/usr/bin/env python3
"""Plays many games unwatched and says how they went.

    python3 games/avernus/tools/measure.py [--games 80] [--jobs 8] [--out DIR]
                                           [--log] [--tally WORD] [--same DIR]
                                           [--profile] [--coverage]

The game folder is copied first, so the files may be edited while the
games run. The games are split over `jobs` runs of the engine, each with
its own seeds (1 to `games`), and their reports are added up: how the
games ended, how deep they got and where they ended, and what killed the
hero. The same seeds give the same games, so a change that is only meant
to tidy must give the same summary: `--same DIR` compares with an earlier
run kept in DIR and fails if a line differs, of the summary or of
counts.txt (how often everything happened, all games together).

  --out DIR     where the copy, the reports and summary.txt go
                (default: a new folder under the system's temporary one)
  --log         also keep every message of the games in DIR/log.txt
  --tally WORD  also print the counts whose name has WORD in it, a game
  --profile     also tell where the scripts' time went (lucerna --profile),
                in the first run: printed and kept in DIR/profile.txt.
                The games run in debug mode then, a little slower
  --coverage    also tell which lines of the scripts ran, all games
                together (lucerna --coverage): DIR/lcov.info, in the
                tracefile format of LCOV, names the real files of the
                game and the engine, so an editor can mark them
  --lucerna EXE the engine (default: build/lucerna)
"""
import argparse, collections, json, os, shutil, subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
GAME = os.path.dirname(HERE)
ROOT = os.path.dirname(os.path.dirname(GAME))


def summary(root, jobs, word):
    ends, killers, tally = collections.Counter(), collections.Counter(), collections.Counter()
    depths, games, turns, lines, gave = {}, 0, 0, [], []
    for i in range(jobs):
        path = os.path.join(root, "s%d" % i, "avernus.report")
        if not os.path.exists(path):
            lines.append("missing: run %d wrote no report (see s%d/out.txt)" % (i, i))
            continue
        report = json.load(open(path))
        games += report["games"]
        turns += report["turns"] * report["games"]
        ends.update(report["ends"])
        killers.update(report["killers"])
        tally.update(report["tally"])
        for depth in report["depths"]:
            at = depths.setdefault(depth["depth"], [0, 0])
            at[0] += depth["reached"]
            at[1] += depth["died"]
        for game in report.get("each", []):
            if game["end"] == "given up":
                gave.append("gave up: seed %s depth %s %s" % (game["seed"], game["depth"], game["by"]))
    lines.append("games %d turns %d %s" % (games, round(turns / max(1, games)), dict(sorted(ends.items()))))
    lines.append("depth reached/died: " + " ".join("%s:%d/%d" % (d, v[0], v[1]) for d, v in sorted(depths.items())))
    lines.append("killers %s" % dict(sorted(killers.items(), key=lambda pair: (-pair[1], pair[0]))))
    lines += sorted(gave)
    extra = []
    if word:
        extra = ["  %s %.2f" % (name, tally[name] / max(1, games)) for name in sorted(tally) if word in name]
    counts = ["%s %d" % (name, tally[name]) for name in sorted(tally)]
    return lines, extra, counts


def coverage(root, jobs):
    """Adds up the lines that ran in every run into root/lcov.info, naming
    the files of the game and the engine's library where they really are,
    and returns a line per file: how many of its lines ran."""
    copy = os.path.join(root, "game")
    runs = collections.defaultdict(collections.Counter)  # file -> line -> runs
    for i in range(jobs):
        path = os.path.join(root, "s%d" % i, "lcov.info")
        if not os.path.exists(path):
            continue
        name = None
        for line in open(path, encoding="utf-8"):
            line = line.rstrip("\n")
            if line.startswith("SF:"):
                name = line[3:]
                if name.startswith(copy + os.sep):
                    name = os.path.join(GAME, name[len(copy) + 1:])
                elif not os.path.isabs(name):
                    name = os.path.join(ROOT, name)
            elif line.startswith("DA:"):
                number, count = line[3:].split(",")
                runs[name][int(number)] += int(count)
    out, lines = [], []
    for name in sorted(runs):
        counts = runs[name]
        out.append("SF:" + name)
        out += ["DA:%d,%d" % (number, counts[number]) for number in sorted(counts)]
        hit = sum(1 for count in counts.values() if count)
        out += ["LH:%d" % hit, "LF:%d" % len(counts), "end_of_record"]
        lines.append("%6.1f%% %5d of %5d lines  %s" % (100 * hit / max(1, len(counts)), hit, len(counts),
                                                       os.path.relpath(name, ROOT)))
    open(os.path.join(root, "lcov.info"), "w", encoding="utf-8").write("\n".join(out) + "\n")
    return lines


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--games", type=int, default=80)
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--first", type=int, default=1, help="the seed of the first game")
    parser.add_argument("--out")
    parser.add_argument("--log", action="store_true")
    parser.add_argument("--tally")
    parser.add_argument("--same")
    parser.add_argument("--profile", action="store_true")
    parser.add_argument("--coverage", action="store_true")
    parser.add_argument("--lucerna", default=os.path.join(ROOT, "build", "lucerna"))
    args = parser.parse_args()
    root = args.out or tempfile.mkdtemp(prefix="avernus-measure-")
    if os.path.exists(root):
        shutil.rmtree(root)
    os.makedirs(root)
    game = os.path.join(root, "game")
    shutil.copytree(GAME, game)
    if args.log:
        # Every message the log is given is printed as well.
        path = os.path.join(game, "core", "log.nox")
        source = open(path, encoding="utf-8").read()
        mark = "  fun note(self, line, kind = nil, place = nil) {"
        assert mark in source, "log.nox: Log.note not found"
        open(path, "w", encoding="utf-8").write(source.replace(mark, mark + '\n    print("LOG %(texts.say(line))");', 1))
    each = -(-args.games // args.jobs)
    env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", SDL_AUDIO_DRIVER="dummy", SDL_RENDER_DRIVER="software")
    runs, seed = [], args.first
    for i in range(args.jobs):
        count = min(each, args.games - (seed - args.first))
        if count <= 0:
            args.jobs = i
            break
        store = os.path.join(root, "s%d" % i)
        os.makedirs(store)
        json.dump({"games": count, "seed": seed, "turns": 40000}, open(os.path.join(store, "avernus.sim"), "w"))
        out = open(os.path.join(store, "out.txt"), "w")
        command = [args.lucerna, os.path.join(game, "main.nox"), "--store", store]
        if args.profile and i == 0:
            command.append("--profile")
        if args.coverage:
            command += ["--coverage", os.path.join(store, "lcov.info")]
        runs.append(subprocess.Popen(command, stdout=out, stderr=subprocess.STDOUT, env=env))
        seed += count
    # An error of the script leaves the engine waiting: such a run is
    # stopped, and the summary says its report is missing.
    while any(run.poll() is None for run in runs):
        time.sleep(2)
        for i, run in enumerate(runs):
            out = open(os.path.join(root, "s%d" % i, "out.txt"), errors="replace").read()
            if run.poll() is None and out.startswith("Error ("):
                print("run %d stopped: %s" % (i, out.split("\n")[0]))
                run.terminate()
    lines, extra, counts = summary(root, args.jobs, args.tally)
    open(os.path.join(root, "summary.txt"), "w").write("\n".join(lines) + "\n")
    open(os.path.join(root, "counts.txt"), "w").write("\n".join(counts) + "\n")
    if args.log:
        with open(os.path.join(root, "log.txt"), "w") as log:
            for i in range(args.jobs):
                for line in open(os.path.join(root, "s%d" % i, "out.txt"), errors="replace"):
                    if line.startswith("LOG ") or "rror" in line:
                        log.write(line)
    print("\n".join(lines + extra))
    if args.profile:
        out = open(os.path.join(root, "s0", "out.txt"), errors="replace").read()
        report = out[out.find("Profile:"):] if "Profile:" in out else "no profile: see s0/out.txt\n"
        open(os.path.join(root, "profile.txt"), "w").write(report)
        print("\n" + report.rstrip())
    if args.coverage:
        print("\nLines that ran:\n" + "\n".join(coverage(root, args.jobs)))
    print("kept in " + root)
    if args.same:
        differs = False
        for name, now in (("summary.txt", lines), ("counts.txt", counts)):
            path = os.path.join(args.same, name)
            if not os.path.exists(path):
                continue
            before = open(path).read().split("\n")[:-1]
            for line in sorted(set(before) ^ set(now)):
                differs = True
                print("  %s: %s" % ("was" if line in before else "now", line))
        if differs:
            print("NOT THE SAME as " + args.same)
            sys.exit(1)
        print("the same as " + args.same)


if __name__ == "__main__":
    main()
