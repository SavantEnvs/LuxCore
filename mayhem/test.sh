#!/usr/bin/env bash
# mayhem/test.sh — known-answer tests for the luxrays code the harnesses fuzz, run against
# upstream's own scene files with the normally-built helper mayhem/build/normal/lux_info
# (built by mayhem/build.sh; this script never compiles). Each check compares exact output:
#   - PLY loading (ascii + binary, normals/uv/colors): submesh/vertex/triangle counts, attribute
#     flags and a coordinate checksum
#   - .ply -> .bpy save + .bpy load round trip (Boost-serialized mesh)
#   - Properties parsing: values, quoting, comments, and a syntax error that must be rejected
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}


INFO="$SRC/mayhem/build/normal/lux_info"
[ -x "$INFO" ] || { echo "test.sh: $INFO missing (run mayhem/build.sh)" >&2; emit_ctrf "luxrays-known-answer" 0 1; exit 1; }
TMP="$(mktemp -d "${TMPDIR:-/tmp}/luxtest.XXXXXX")"
trap 'rm -rf "$TMP"' EXIT

passed=0; failed=0
check() { # check <name> <expected> <actual>
	if [ "$2" == "$3" ]; then passed=$((passed+1)); echo "PASS $1"
	else failed=$((failed+1)); echo "FAIL $1"; echo "  expected: $2"; echo "  actual:   $3"; fi
}

while IFS='|' read -r f expect; do
	[ -n "$f" ] || continue
	check "ply $f" "$f $expect" "$("$INFO" "$f" 2>&1)"
done <<'EOF'
scenes/displacement/multi-submesh/cube-top.ply|submeshes=1 vertices=8 triangles=4 n=0 uv=0 col=0 a=0 sum=0.04
scenes/causticcube/mesh-00000.ply|submeshes=1 vertices=4 triangles=2 n=1 uv=0 col=0 a=0 sum=106.79
scenes/classroom/lights.ply|submeshes=1 vertices=540 triangles=720 n=1 uv=0 col=1 a=0 sum=-262.43
scenes/juice/test-juice.ply|submeshes=1 vertices=24 triangles=12 n=1 uv=1 col=0 a=0 sum=0.41
scenes/displacement/plane.ply|submeshes=1 vertices=100 triangles=162 n=1 uv=1 col=0 a=0 sum=521.80
scenes/manylights/mesh-00001.ply|submeshes=1 vertices=24 triangles=12 n=1 uv=0 col=0 a=0 sum=133.91
scenes/cornell/Grey.ply|submeshes=1 vertices=4 triangles=2 n=0 uv=0 col=0 a=0 sum=76.86
EOF

"$INFO" -s scenes/juice/test-juice.ply "$TMP/juice.bpy" >/dev/null 2>&1
check "bpy round trip" "$TMP/juice.bpy submeshes=1 vertices=24 triangles=12 n=1 uv=1 col=0 a=0 sum=0.41" "$("$INFO" "$TMP/juice.bpy" 2>&1)"
"$INFO" -s scenes/juice/test-juice.ply "$TMP/juice.ply" >/dev/null 2>&1
check "ply save round trip" "$TMP/juice.ply submeshes=1 vertices=24 triangles=12 n=1 uv=1 col=0 a=0 sum=0.41" "$("$INFO" "$TMP/juice.ply" 2>&1)"

printf '# comment\nscene.camera.lookat = 1 2.5 -3  0 0 0\nscene.name = "a b" "c"\n  opt.flag = true\nnum = 1e3\n' > "$TMP/p.cfg"
check "properties parse" 'scene.camera.lookat = "1" "2.5" "-3" "0" "0" "0"
scene.name = "a b" "c"
opt.flag = "true"
num = "1e3"' "$("$INFO" -p "$TMP/p.cfg" 2>&1)"
printf 'bad line without equals\n' > "$TMP/bad.cfg"
check "properties syntax error" "error Syntax error in a Properties at line 1" "$("$INFO" -p "$TMP/bad.cfg" 2>&1)"
check "properties simple.cfg" 'film.width = "640"' "$("$INFO" -p scenes/simple/simple.cfg 2>&1 | grep -F 'film.width')"

emit_ctrf "luxrays-known-answer" "$passed" "$failed"
