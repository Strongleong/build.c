#!/bin/sh
set -eu

dir=".side_effects/$1"
mkdir -p "$dir/src" "$dir/tests"
cp CHANGELOG.md build.c "$dir"/

if [ "$1" = real ]; then
  cp -R docs include "$dir"/
fi

cd "$dir"

# Keep release away from the checkout and its remote.
git init -q
git symbolic-ref HEAD refs/heads/master
git config user.name Tester
git config user.email tester@example.org
git config commit.gpgsign false
git config tag.gpgsign false
git init -q --bare .git/origin.git
git remote add origin .git/origin.git

printf '%s\n' build build.exe out compile_commands.json > .gitignore
echo 'int main(void) { return 0; }' > src/main.c
cp src/main.c app.c
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) cc build.c -o build.exe ;;
  *) cc build.c -o build ;;
esac

# The marker must be present in the tagged commit.
cat > tests/test.tspec <<EOF
:version 2

:test marker
:command touch
:blob executable 5
touch
:blob args 9
../tested
:int return ${2:-0}
EOF
