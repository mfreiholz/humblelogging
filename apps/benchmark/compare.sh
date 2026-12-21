#!/usr/bin/env bash
#
# Compares the performance of different versions of the library.
#
#   apps/benchmark/compare.sh [revision...]
#
# Every argument is a git revision or "worktree" (current files, including
# uncommitted changes). Default: HEAD worktree
#
# All versions are built in release mode with the current benchmark source.
# The runs of all versions are interleaved and the median is printed as
# Markdown table (million events per second, higher is better).
#
# Environment variables:
#   THREADS  Thread count of the multi-threaded runs (default: number of CPUs)
#   ROUNDS   Runs per version and scenario (default: 5)
#   FILTER   Only run scenarios matching this regular expression, e.g. "File"
#   TMPDIR   Location of builds and log files
#
set -euo pipefail
export LC_ALL=C

repo=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)
threads=${THREADS:-$(nproc)}
rounds=${ROUNDS:-5}
revisions=("$@")
[ ${#revisions[@]} -gt 0 ] || revisions=(HEAD worktree)

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# Name | total events | benchmark arguments after [eventsPerThread]
scenarios=(
	"Disabled level|20000000|null 0 simple info"
	"Null appender|5000000|null 0"
	"Null appender, printf-style|5000000|null 1"
	"File, SimpleFormatter|1000000|file 0 simple"
	"File, PatternFormatter|1000000|file 0 pattern"
	"Rolling file, SimpleFormatter|1000000|rfile 0 simple"
	"Daily file, SimpleFormatter|1000000|daily 0 simple"
	"Async file, SimpleFormatter|1000000|async 0 simple"
)

names=()
for i in "${!revisions[@]}"; do
	rev=${revisions[$i]}
	if [ "$rev" = worktree ]; then
		src=$repo
		names+=(worktree)
	else
		src=$work/src$i
		mkdir "$src"
		git -C "$repo" archive "$rev" | tar -x -C "$src"
		cp "$repo/apps/benchmark/main.cpp" "$src/apps/benchmark/main.cpp"
		names+=("$(git -C "$repo" rev-parse --short "$rev")")
	fi
	echo "Building ${names[$i]} ..." >&2
	if ! { cmake -S "$src" -B "$work/build$i" -DCMAKE_BUILD_TYPE=Release -DBuildTests=OFF &&
		cmake --build "$work/build$i" --target benchmark; } >"$work/build.log" 2>&1; then
		cat "$work/build.log" >&2
		exit 1
	fi
done

median() {
	sort -n | awk '{ v[NR] = $1 } END { print (NR % 2) ? v[(NR + 1) / 2] : (v[NR / 2] + v[NR / 2 + 1]) / 2 }'
}

header="Scenario | Threads"
line="---------|--------"
for name in "${names[@]}"; do
	header+=" | $name"
	line+="|------:"
done
echo "$header"
echo "$line"

mkdir "$work/run"
cd "$work/run"
thread_counts=(1)
[ "$threads" -eq 1 ] || thread_counts+=("$threads")
for t in "${thread_counts[@]}"; do
	for scenario in "${scenarios[@]}"; do
		IFS='|' read -r title events args <<<"$scenario"
		[[ $title =~ ${FILTER:-} ]] || continue
		for ((r = 0; r < rounds; ++r)); do
			for i in "${!revisions[@]}"; do
				rm -f ./*.log*
				# Versions without the appender of the scenario print nothing.
				# shellcheck disable=SC2086
				{ "$work/build$i/apps/benchmark/benchmark" "$t" $((events / t)) $args 2>/dev/null || true; } |
					awk '/Throughput:/ { print $2 }' >>"$work/result.$t.$title.$i"
			done
		done
		row="$title | $t"
		for i in "${!revisions[@]}"; do
			if [ -s "$work/result.$t.$title.$i" ]; then
				row+=" | $(median <"$work/result.$t.$title.$i" | awk '{ printf "%.2f", $1 / 1000000 }')"
			else
				row+=" | -"
			fi
		done
		echo "$row"
	done
done
