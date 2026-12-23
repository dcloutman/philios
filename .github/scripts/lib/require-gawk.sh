# Defines require_gawk for the Bash scripts in .github/scripts. Source this file after setting
# program_name. require_gawk sets awk_bin to a GNU awk of at least version 5.2.1, or exits with
# status 2 and installation instructions.

readonly minimum_gawk_version=5.2.1

require_gawk() {
  local candidate='' version=''
  if command -v gawk >/dev/null 2>&1; then
    candidate=gawk
  elif awk --version 2>/dev/null | head -n 1 | grep -q '^GNU Awk '; then
    candidate=awk
  fi
  if [[ -n $candidate ]]; then
    version=$("$candidate" --version 2>/dev/null | head -n 1 | sed -nE 's/^GNU Awk ([0-9]+(\.[0-9]+)*).*/\1/p')
  fi

  if [[ -n $version ]]; then
    local -a have want
    IFS=. read -r -a have <<<"$version"
    IFS=. read -r -a want <<<"$minimum_gawk_version"
    local i
    for i in 0 1 2; do
      if ((10#${have[i]:-0} > 10#${want[i]})); then awk_bin=$candidate; return 0; fi
      if ((10#${have[i]:-0} < 10#${want[i]})); then break; fi
      if ((i == 2)); then awk_bin=$candidate; return 0; fi
    done
    printf '%s: GNU awk %s is too old. Version %s or later is required.\n' \
      "$program_name" "$version" "$minimum_gawk_version" >&2
  else
    printf '%s: GNU awk %s or later is required, but it was not found.\n' \
      "$program_name" "$minimum_gawk_version" >&2
  fi

  if [[ $(uname -s) == Darwin ]]; then
    if [[ -z $version ]]; then
      printf 'macOS includes BSD awk, which this script does not support. Install GNU awk with Homebrew:\n' >&2
      printf '  brew install gawk\n' >&2
    else
      printf 'Upgrade GNU awk with Homebrew:\n' >&2
      printf '  brew update && brew upgrade gawk\n' >&2
    fi
    printf 'Homebrew installs the command as "gawk". Make sure \"$(brew --prefix)/bin\" is on your PATH.\n' >&2
  else
    printf 'Install GNU awk %s or later with your package manager, for example "sudo apt install gawk".\n' \
      "$minimum_gawk_version" >&2
  fi
  exit 2
}
