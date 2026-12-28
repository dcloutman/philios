# Writes and checks the version 1 Philios workflow documents. The philios-doc script runs this
# program after lib/philios-doc-format.awk. Run "philios-doc --help" for the commands.
#
# Variables set by philios-doc:
#   type, cmd       document type and command
#   plan_id         exact plan file name stem
#   today           date for new rounds, sessions, and entries (YYYY-MM-DD)
#   unit            review unit: P, A, or S for a plan review, T<n> for a code review
#   task            task number, for task and note commands
#   arg1, arg2      positional command arguments
#   title, target_version, doc_display
# Input files are tagged with "role=<role>" assignments: "aux" files are other documents of the
# plan that the command reads, "doc" is the document the command changes or checks, and "stdin"
# holds the text that the caller piped in.

BEGIN {
  pd_setup()
  failed = 0
  N = 0
  IN_N = 0
}

BEGINFILE {
  if (role == "doc" || role == "aux") {
    file_type = (role == "doc") ? type : aux_type
    error_mark = pd_error_count
    pd_begin(file_type, role == "doc" ? doc_display : "")
    if (role == "aux") aux_present[aux_type] = 1
  }
}

role == "doc" { L[++N] = $0; sub(/\r$/, "", L[N]); doc_scan(file_type, $0, FNR); next }
role == "aux" { doc_scan(file_type, $0, FNR); next }
role == "stdin" { IN[++IN_N] = $0; next }

ENDFILE {
  if (role == "aux") {
    aux_v1[aux_type] = pd_marker_seen[aux_type]
    pd_error_count = error_mark
  }
}

END {
  if (failed) exit 1
  run()
  exit failed
}

# ---------------------------------------------------------------------------------------------
# Scanning of the document types that the shared library does not model.

function doc_scan(t, line, nr) {
  pd_scan(line, nr)
  if (nr > 1 && (t == "grill" || t == "notes" || t == "architecture")) outline_scan(t, line, nr)
  if (nr > 1 && t == "plan") plan_extra_scan(line, nr)
}

# Records the level 1 to 3 headings of grill records, notes, and architecture records.
function outline_scan(t, line, nr,    h, level, text, m, n) {
  sub(/\r$/, "", line)
  level = match(line, /^(#+)[ \t]+(.*)$/, h) ? length(h[1]) : 0
  text = level ? pd_trim(h[2]) : ""
  if (level == 1) {
    if (title_line) pd_error(nr, "Only one level 1 heading is allowed.")
    title_line = nr; title_text = text
    return
  }
  if (level == 2) {
    n = ++h2_count
    h2_text[n] = text; h2_line[n] = nr; h2_end[n] = nr; h3_count[n] = 0
    cur_h3 = 0
    return
  }
  if (h2_count == 0) {
    if (line ~ /[^ \t]/ && nr != title_line) pd_error(nr, "Text must follow a level 2 heading.")
    return
  }
  n = h2_count
  if (line ~ /[^ \t]/) h2_end[n] = nr
  if (level == 3) {
    cur_h3 = ++h3_count[n]
    h3_text[n, cur_h3] = text; h3_line[n, cur_h3] = nr; h3_end[n, cur_h3] = nr; h3_rows[n, cur_h3] = 0
    return
  }
  if (cur_h3 == 0) return
  if (line ~ /[^ \t]/) h3_end[n, cur_h3] = nr
  if (pd_trim(line) == "None.") h3_none[n, cur_h3] = nr
  if (pd_table_cells(line) > 0) {
    if (pd_cells[1] ~ /^-+$/) h3_sep[n, cur_h3] = nr
    else if (!h3_header[n, cur_h3]) h3_header[n, cur_h3] = line
    else {
      h3_rows[n, cur_h3]++
      if (t == "grill" && h3_text[n, cur_h3] == "Decisions") {
        decision_ids[++decision_count] = pd_cells[1]
        decision_line[decision_count] = nr
      }
    }
  }
}

# Records the Revision History and Review Disposition entries of a plan.
function plan_extra_scan(line, nr,    m, n) {
  sub(/\r$/, "", line)
  if (pd_cur_psec == "12. Revision History" && match(line, "^- \\*\\*Revision ([1-9][0-9]*) \\((" PD_DATE_RE ")\\)\\.\\*\\* ", m)) {
    revision_numbers[++revision_count] = m[1] + 0
    revision_line[revision_count] = nr
  }
  if (pd_cur_psec == "11. Review Disposition" && pd_table_cells(line) > 0) {
    if (pd_cells[1] == "Finding" || pd_cells[1] ~ /^-+$/) return
    n = ++disposition_count
    disposition_id[n] = pd_cells[1]
    disposition_line[n] = nr
    disposition_cells[n] = pd_table_cells(line)
    disposition_value[n] = pd_cells[4]
    disposition_row[pd_cells[1]] = nr
  }
  if (pd_cur_psec == "11. Review Disposition" && pd_trim(line) == "None.") disposition_none = nr
  if (pd_cur_psec == "12. Revision History" && pd_trim(line) == "None.") revision_none = nr
}

# ---------------------------------------------------------------------------------------------
# Messages, input records, and rendering.

function fail(message) {
  printf "philios-doc: %s\n", message > "/dev/stderr"
  failed = 1
  exit 1
}

function note(message) { printf "%s\n", message > "/dev/stderr" }

# Returns the canonical form of a key or value that may differ in case, hyphens, or underscores.
function canon_text(text) {
  text = tolower(pd_trim(text))
  gsub(/[-_]+/, " ", text)
  gsub(/[ \t]+/, " ", text)
  return text
}

# Returns the entry of the "|"-separated list that matches value apart from case, hyphens, and
# underscores, or "".
function pick(value, list,    items, n, i) {
  n = split(list, items, "|")
  for (i = 1; i <= n; i++) if (canon_text(items[i]) == canon_text(value)) return items[i]
  return ""
}

function list_words(list,    out) {
  out = list
  gsub(/\|/, "\", \"", out)
  return "\"" out "\""
}

# Parses standard input into REC_N records. With an empty keys list, each record is free text in
# REC_TEXT[r]. Otherwise each record maps the field labels of keys to text in REC[r, label]. When
# multi is 1, a line "---" separates records.
function parse_records(keys, multi,    i, line, m, label, r, cur) {
  REC_N = 0
  delete REC; delete REC_HAS; delete REC_TEXT
  r = 0
  cur = ""
  for (i = 1; i <= IN_N; i++) {
    line = IN[i]
    sub(/\r$/, "", line)
    if (multi && line ~ /^---[ \t]*$/) { r = 0; cur = ""; continue }
    if (keys == "") {
      if (r == 0) { if (line ~ /^[ \t]*$/) continue; r = ++REC_N; REC_TEXT[r] = line; continue }
      REC_TEXT[r] = REC_TEXT[r] "\n" line
      continue
    }
    if (match(line, /^([A-Za-z][A-Za-z0-9 ._-]*):([ \t].*|)$/, m)) {
      label = pick(m[1], keys)
      if (label == "") fail("standard input line " i ": unknown field \"" m[1] "\". Expected " list_words(keys) ".")
      if (r == 0) r = ++REC_N
      if (REC_HAS[r, label]) fail("standard input line " i ": the field \"" m[1] "\" appears twice in one record.")
      REC_HAS[r, label] = 1
      REC[r, label] = pd_trim(m[2])
      cur = label
    } else if (line ~ /^[ \t]*$/) {
      if (cur != "") REC[r, cur] = REC[r, cur] "\n"
    } else if (line ~ /^[ \t]/) {
      if (cur == "") fail("standard input line " i ": indented text must follow a field.")
      sub(/^(  |\t)/, "", line)
      REC[r, cur] = REC[r, cur] "\n" line
    } else {
      fail("standard input line " i ": a line must start with a field name, such as \"" \
        tolower(substr(keys, 1, index(keys "|", "|") - 1)) ":\", or be indented to continue the previous field.")
    }
  }
  for (r = 1; r <= REC_N; r++) {
    if (keys == "") REC_TEXT[r] = strip_blank_edges(REC_TEXT[r])
  }
  if (REC_N == 0) fail("standard input is empty. Pipe the text in with a quoted here-document, such as <<'EOF'.")
}

function strip_blank_edges(text) {
  sub(/^([ \t]*\n)+/, "", text)
  sub(/(\n[ \t]*)+$/, "", text)
  return text
}

# Returns the text of a field, with surrounding blank lines removed.
function field(r, label,    text) {
  text = strip_blank_edges(REC[r, label])
  sub(/^\n+/, "", text)
  return text
}

function require_fields(r, keys, what,    items, n, i) {
  n = split(keys, items, "|")
  for (i = 1; i <= n; i++) {
    if (!REC_HAS[r, items[i]] || pd_trim(field(r, items[i])) == "") {
      fail(what " " r " has no \"" tolower(items[i]) "\" field. Each record needs " list_words(keys) ".")
    }
  }
}

# Rejects text that would break the document structure. Headings of level min_heading or deeper
# are allowed; use 7 to forbid every heading.
function check_text(text, what, min_heading,    lines, n, i, h) {
  if (index(text, "<!-- philios-doc")) fail(what " may not contain \"<!-- philios-doc\".")
  n = split(text, lines, "\n")
  for (i = 1; i <= n; i++) {
    if (match(lines[i], /^[ \t]{0,3}(#{1,6})([ \t]|$)/, h)) {
      if (length(h[1]) < min_heading || lines[i] !~ /^#/) {
        fail(what " may not contain the heading \"" lines[i] "\"." \
          (min_heading <= 6 ? " Use headings of level " min_heading " or deeper at the start of a line." : ""))
      }
    }
  }
}

function single_line(text, what) {
  if (index(text, "\n")) fail(what " must be one line.")
  check_text(text, what, 7)
  return pd_trim(text)
}

# Renders "- **Label:** text" with continuation lines indented under the list item.
function render_item(label, text,    lines, n, i, out) {
  n = split(text, lines, "\n")
  out = "- **" label ":** " lines[1]
  for (i = 2; i <= n; i++) out = out "\n" (lines[i] ~ /^[ \t]*$/ ? "" : "  " lines[i])
  return out
}

function render_list_item(text,    lines, n, i, out) {
  n = split(text, lines, "\n")
  out = "- " lines[1]
  for (i = 2; i <= n; i++) out = out "\n" (lines[i] ~ /^[ \t]*$/ ? "" : "  " lines[i])
  return out
}

function render_cell(text) {
  gsub(/[ \t]*\n[ \t]*/, " ", text)
  text = pd_trim(text)
  gsub(/\\\|/, "\001", text)
  gsub(/\|/, "\\|", text)
  gsub(/\001/, "\\|", text)
  return text
}

# ---------------------------------------------------------------------------------------------
# Edits. The output is the document with replaced lines and blocks inserted after given lines.

function replace_line(nr, text) { REPL[nr] = text; REPL_SET[nr] = 1 }

# Inserts block after line nr, separated from the line above by a blank line.
function insert_after(nr, block) { INS[nr] = INS[nr] "\n\n" block }

# Inserts text directly after line nr, for list items and table rows.
function append_lines(nr, text) { INS[nr] = INS[nr] "\n" text }

# Inserts text into a section that holds "None." at none_nr or ends at end_nr. Blocks are
# separated by blank lines, and list items and table rows are not.
function add_to_section(none_nr, end_nr, text, is_block) {
  if (none_nr) replace_line(none_nr, text)
  else if (is_block) insert_after(end_nr, text)
  else append_lines(end_nr, text)
}

function last_line(    n) {
  n = pd_last_text_line[type]
  return n > 1 ? n : 1
}

function emit(    i, n) {
  n = last_line()
  for (i = 1; i <= n; i++) {
    print (REPL_SET[i] ? REPL[i] : L[i])
    if (INS[i] != "") print substr(INS[i], 2)
  }
}

# Replaces the empty document with the lines of text and rescans them.
function load_new(text,    lines, n, i) {
  n = split(text, lines, "\n")
  N = 0
  pd_begin(type, doc_display)
  for (i = 1; i <= n; i++) { L[++N] = lines[i]; doc_scan(type, lines[i], i) }
}

# ---------------------------------------------------------------------------------------------
# Command dispatch.

function run() {
  if (cmd == "check") { check(); return }
  if (pd_is_review[type]) review_command()
  else if (type == "tasks") tasks_command()
  else if (type == "notes") notes_command()
  else if (type == "architecture") architecture_command()
  else if (type == "grill") grill_command()
  else if (type == "plan") plan_command()
  if (!failed && !no_emit) emit()
}

function require_v1() {
  if (N == 0) fail(doc_display " does not exist.")
  if (!pd_marker_seen[type]) {
    fail(doc_display " is not a version 1 document. It must start with \"" pd_marker(type) "\".")
  }
}

# ---------------------------------------------------------------------------------------------
# Review documents.

function review_skeleton(    text) {
  text = pd_marker(type) "\n# " sprintf(pd_title[type], plan_id)
  if (type == "plan-review") {
    text = text "\n\n**Overall verdict:** Pending\n\n## Plan Review\n\n## Architecture Review\n\n## Security Review"
  }
  return text
}

function review_command(    u, li) {
  if (cmd == "start-round") {
    if (N == 0) {
      if (type == "plan-review" && unit != "P") fail(doc_display " does not exist. The Plan Review creates it.")
      load_new(review_skeleton())
    }
    require_v1()
    pd_finish_reviews()
    start_round()
    return
  }
  require_v1()
  pd_finish_reviews()
  if (cmd == "set-status") { set_status(); return }
  u = unit
  li = pd_rounds[u]
  if (li == 0 || pd_verdict[u, li] != "PENDING") {
    fail(pd_unit_label(type, u) " has no open round. Start one with \"philios-doc " type " start-round\".")
  }
  if (cmd == "add-finding") add_findings(u, li)
  else if (cmd == "add-question") add_questions(u, li)
  else if (cmd == "set-verdict") set_verdict(u, li)
  else fail("unknown command \"" cmd "\" for " type ".")
}

function start_round(    u, li, r, kind, subs, n, i, block, rows, k, id, heading, at, carried) {
  u = unit
  li = pd_rounds[u]
  if (li > 0 && pd_verdict[u, li] == "PENDING") {
    fail("round " pd_rnum[u, li] " of " pd_unit_label(type, u) " is still open. Set its verdict first.")
  }
  if (type == "plan-review" && u == "A" && \
      (pd_overall_raw != "Pending architecture review" || pd_verdict["P", pd_rounds["P"]] != "GO")) {
    fail("the Architecture Review needs a latest Plan Review verdict of Go and the overall verdict " \
      "\"Pending architecture review\". The overall verdict is \"" pd_overall_raw "\".")
  }
  if (type == "plan-review" && u == "S" && \
      (pd_overall_raw != "Pending security review" || pd_verdict["A", pd_rounds["A"]] != "GO")) {
    fail("the Security Review needs a latest Architecture Review verdict of Go and the overall verdict " \
      "\"Pending security review\". The overall verdict is \"" pd_overall_raw "\".")
  }
  if (type == "code-review") {
    k = substr(u, 2) + 0
    if (!aux_present["tasks"] || !aux_v1["tasks"]) fail("the code review needs a version 1 task record.")
    if (!pd_t_seen[k]) fail("the task record has no task " k ".")
    if (pd_t_field[k, "Implementation"] != "Done") {
      fail("task " k " has Implementation \"" pd_t_field[k, "Implementation"] "\". Review it after it is Done.")
    }
  }

  r = li + 1
  kind = pd_kind(type, u)
  heading = type == "plan-review" ? "### Round " r " (" today ")" \
    : type == "code-review" ? "## Task " substr(u, 2) " Round " r " (" today ")" : "## Round " r " (" today ")"
  block = heading "\n\n**" pd_verdict_label(type, u) ":** " pd_verdict_text(type, "PENDING")
  rows = ""
  carried = ""
  for (k = 1; k <= pd_f_count; k++) {
    id = pd_fids[k]
    if (pd_f_unit[id] == u && pd_is_open(pd_f_status[id])) {
      rows = rows "\n| " id " | " PD_FILL " | " PD_FILL " |"
      carried = carried (carried == "" ? "" : ", ") id
    }
  }
  n = split(pd_subs[kind], subs, "|")
  for (i = 1; i <= n; i++) {
    block = block "\n\n" substr("######", 1, pd_round_level(type) + 1) " " subs[i] "\n\n"
    if (subs[i] == "Earlier findings") block = block (rows == "" ? "None." : "| ID | Status | Reason |\n|----|--------|--------|" rows)
    else if (subs[i] == "Findings" || subs[i] ~ /^Open questions/) block = block "None."
    else block = block PD_FILL
  }
  at = type == "plan-review" ? pd_section_end[u] : last_line()
  insert_after(at, block)
  note(doc_display ": started round " r " of " pd_unit_label(type, u) ".")
  if (carried != "") note("Record a status for each earlier finding with \"set-status\": " carried ".")
  note("Replace each \"" PD_FILL "\" line in the round with your text before you set the verdict.")
}

function add_findings(u, li,    kind, keys, r, sev, ftitle, prefix, next_index, block, out, items, n, j, value, ids) {
  kind = pd_kind(type, u)
  keys = "Severity|Title|" pd_fields[kind]
  parse_records(keys, 1)
  prefix = pd_id_prefix(type, u, pd_rnum[u, li])
  next_index = pd_fcount_round[u, li]
  out = ""
  ids = ""
  for (r = 1; r <= REC_N; r++) {
    require_fields(r, keys, "finding")
    sev = pick(field(r, "Severity"), "Critical|High|Medium|Low")
    if (sev == "") fail("finding " r " has severity \"" field(r, "Severity") "\". Use Critical, High, Medium, or Low.")
    ftitle = single_line(field(r, "Title"), "The title of finding " r)
    block = substr("######", 1, pd_round_level(type) + 2) " " prefix (++next_index) " " sev ": " ftitle "\n"
    n = split(pd_fields[kind], items, "|")
    for (j = 1; j <= n; j++) {
      value = field(r, items[j])
      check_text(value, "The \"" tolower(items[j]) "\" field of finding " r, 7)
      if (items[j] == "Tasks") value = check_task_list(value, r)
      if (items[j] == "Area") {
        value = pick(value, pd_final_area_list)
        if (value == "") fail("finding " r " has an unknown area. Use one of " list_words(pd_final_area_list) ".")
      }
      block = block "\n" render_item(items[j], value)
    }
    out = out (out == "" ? "" : "\n\n") block
    ids = ids (ids == "" ? "" : ", ") prefix next_index " (" sev ")"
  }
  add_to_section(pd_none_line[u, li, "Findings"], pd_sub_end[u, li, "Findings"], out, 1)
  note(doc_display ": added " ids ".")
}

# Checks a list of task numbers such as "2, 5" against the task record and returns it normalized.
function check_task_list(value, r,    parts, n, i, out, k) {
  value = pd_trim(value)
  n = split(value, parts, /[ \t]*,[ \t]*/)
  out = ""
  for (i = 1; i <= n; i++) {
    if (parts[i] !~ /^[1-9][0-9]*$/) fail("finding " r " has tasks \"" value "\". List task numbers, such as \"2, 5\".")
    k = parts[i] + 0
    if (aux_present["tasks"] && !pd_t_seen[k]) fail("finding " r " names task " k ", which the task record does not have.")
    out = out (out == "" ? "" : ", ") k
  }
  return out
}

function add_questions(u, li,    r, out, qname) {
  parse_records("", 1)
  out = ""
  for (r = 1; r <= REC_N; r++) {
    check_text(REC_TEXT[r], "Question " r, 7)
    out = out (out == "" ? "" : "\n") render_list_item(REC_TEXT[r])
  }
  qname = "Open questions for the developer"
  add_to_section(pd_none_line[u, li, qname], pd_sub_end[u, li, qname], out, 0)
  note(doc_display ": added " REC_N " open question" (REC_N == 1 ? "" : "s") " to " pd_unit_label(type, u) ".")
}

function set_status(    id, u, li, st, reason, row) {
  id = arg1
  u = pd_id_unit(type, id)
  if (u == "" || !pd_f_seen[id]) fail("the document has no finding " id ".")
  li = pd_rounds[u]
  if (pd_verdict[u, li] != "PENDING") {
    fail(pd_unit_label(type, u) " has no open round. Start one before you record the status of " id ".")
  }
  if (pd_f_round[id] >= li) fail("finding " id " was raised in the open round, so it has no earlier status.")
  st = pick(arg2, "Resolved|Partially resolved|Unresolved|Withdrawn")
  if (st == "") fail("unknown status \"" arg2 "\". Use Resolved, Partially resolved, Unresolved, or Withdrawn.")
  parse_records("", 0)
  check_text(REC_TEXT[1], "The reason", 7)
  reason = render_cell(REC_TEXT[1])
  row = "| " id " | " st " | " reason " |"
  # A finding that was closed when the round started has no row. Recording a status for it
  # reopens it or confirms that it stays closed.
  if (pd_srow_seen[u, li, id]) replace_line(pd_srow_line[u, li, id], row)
  else add_to_section(pd_none_line[u, li, "Earlier findings"], pd_sub_end[u, li, "Earlier findings"], \
    pd_none_line[u, li, "Earlier findings"] ? "| ID | Status | Reason |\n|----|--------|--------|\n" row : row, 0)
  note(doc_display ": " id " is " st ".")
}

function set_verdict(u, li,    token, k, id, overall, problems) {
  token = arg1 == "" ? "" : pick(arg1, "Go|No-go")
  if (token == "") fail("the verdict must be go or no-go.")
  token = token == "Go" ? "GO" : "NO-GO"
  if (pd_fill_count[u, li] > 0) {
    fail("round " pd_rnum[u, li] " of " pd_unit_label(type, u) " still has " pd_fill_count[u, li] \
      " \"" PD_FILL "\" placeholder(s). Replace them, and record a status for each earlier finding.")
  }
  if (token == "GO") {
    problems = ""
    if (pd_questions[u, li] > 0) problems = problems " The round lists " pd_questions[u, li] " open question(s)."
    if (type == "code-review" && pd_open_all(u) > 0) problems = problems " " pd_open_all(u) " finding(s) are open. A task review is GO only with no open finding."
    if (type != "code-review" && pd_open_high(u) > 0) problems = problems " " pd_open_high(u) " Critical or High finding(s) are open."
    if (problems != "") fail("the verdict cannot be Go." problems)
  }
  replace_line(pd_vline[u, li], "**" pd_verdict_label(type, u) ":** " pd_verdict_text(type, token))
  note(doc_display ": " pd_unit_label(type, u) " round " pd_rnum[u, li] " verdict is " pd_verdict_text(type, token) ".")
  if (type == "plan-review") {
    overall = token == "NO-GO" ? "No-go" : u == "P" ? "Pending architecture review" : u == "A" ? "Pending security review" : "Go"
    replace_line(pd_overall_line, "**Overall verdict:** " overall)
    note(doc_display ": the overall verdict is " overall ".")
  }
}

# ---------------------------------------------------------------------------------------------
# Implementation task record.

function tasks_skeleton() {
  return pd_marker("tasks") "\n# " sprintf(pd_title["tasks"], plan_id) "\n\n## Progress values\n\n" \
    "- `Stub and tests` and `Implementation` are `Pending`, `In progress`, or `Done`.\n" \
    "- `Review` is `Pending`, `In progress`, `GO`, or `NO-GO`.\n" \
    "- `Revision` is `Not required`, `Pending`, or `Done`.\n" \
    "- A dependency is complete when its `Stub and tests` and `Implementation` fields are `Done` and its `Review` field is `GO`.\n" \
    "- Change a progress field only with `philios-doc tasks set-progress`.\n\n" \
    "## Summary\n\n" PD_FILL "\n\n## Change log\n\n- " today ": Created the task record."
}

function tasks_command() {
  if (cmd == "create") {
    if (N > 0) fail(doc_display " already exists.")
    load_new(tasks_skeleton())
    note(doc_display ": created. Replace the \"" PD_FILL "\" line in the Summary, then add tasks with \"add-task\".")
    return
  }
  require_v1()
  if (cmd == "add-task") add_tasks()
  else if (cmd == "set-progress") set_progress()
  else if (cmd == "add-change") add_change()
  else if (cmd == "get") get_field()
  else fail("unknown command \"" cmd "\" for tasks.")
}

function add_tasks(    keys, r, n, k, block, out, deps, parts, c, i, j, items, value) {
  keys = "Title|Plan references|Dependencies|Scope|Implementation objective|Stub and unit-test work|Acceptance criteria"
  parse_records(keys, 1)
  n = 0
  for (k = 1; k <= pd_t_count; k++) if (pd_t_order[k] > n) n = pd_t_order[k]
  out = ""
  for (r = 1; r <= REC_N; r++) {
    require_fields(r, keys, "task")
    n++
    deps = pd_trim(field(r, "Dependencies"))
    if (canon_text(deps) == "none") deps = "None"
    else {
      c = split(deps, parts, /[ \t]*,[ \t]*/)
      deps = ""
      for (i = 1; i <= c; i++) {
        if (parts[i] !~ /^[1-9][0-9]*$/ || parts[i] + 0 >= n || (!pd_t_seen[parts[i] + 0] && parts[i] + 0 < n - r + 1)) {
          fail("task " n " (record " r ") has dependencies \"" field(r, "Dependencies") "\". Use \"None\" or numbers of earlier tasks, such as \"1, 3\".")
        }
        deps = deps (deps == "" ? "" : ", ") parts[i] + 0
      }
    }
    block = "## Task " n ": " single_line(field(r, "Title"), "The title of task " r) "\n"
    c = split(keys, items, "|")
    for (j = 2; j <= c; j++) {
      value = items[j] == "Dependencies" ? deps : field(r, items[j])
      check_text(value, "The \"" tolower(items[j]) "\" field of task " r, 7)
      block = block "\n" render_item(items[j], value)
    }
    block = block "\n- **Stub and tests:** Pending\n- **Implementation:** Pending\n- **Review:** Pending\n- **Revision:** Not required"
    out = out (out == "" ? "" : "\n\n") block
  }
  insert_after(last_line(), out)
  note(doc_display ": added " REC_N " task" (REC_N == 1 ? "" : "s") ", ending with task " n ".")
}

function set_progress(    k, f, v, deps, parts, c, i, d) {
  k = task + 0
  if (!pd_t_seen[k]) fail("the task record has no task " task ".")
  f = pick(arg1, "Stub and tests|Implementation|Review|Revision")
  if (f == "") fail("unknown progress field \"" arg1 "\". Use \"Stub and tests\", \"Implementation\", \"Review\", or \"Revision\".")
  v = pick(arg2, pd_progress_values[f])
  if (v == "") fail("\"" f "\" cannot be \"" arg2 "\". Use " list_words(pd_progress_values[f]) ".")
  if (f == "Stub and tests" && v != "Pending") {
    deps = pd_t_field[k, "Dependencies"]
    if (deps != "None") {
      c = split(deps, parts, /[ \t]*,[ \t]*/)
      for (i = 1; i <= c; i++) {
        d = parts[i] + 0
        if (pd_t_field[d, "Stub and tests"] != "Done" || pd_t_field[d, "Implementation"] != "Done" || pd_t_field[d, "Review"] != "GO") {
          fail("task " k " depends on task " d ", which is not complete.")
        }
      }
    }
  }
  if (f == "Implementation" && v != "Pending" && pd_t_field[k, "Stub and tests"] != "Done") {
    fail("task " k " has Stub and tests \"" pd_t_field[k, "Stub and tests"] "\". Implement it after its stubs are Done.")
  }
  if (!pd_t_fline[k, f]) fail("task " k " has no \"" f "\" field.")
  replace_line(pd_t_fline[k, f], "- **" f ":** " v)
  note(doc_display ": task " k " " f " is " v ".")
}

function add_change(    r, out) {
  parse_records("", 1)
  out = ""
  for (r = 1; r <= REC_N; r++) {
    check_text(REC_TEXT[r], "Change " r, 7)
    out = out (out == "" ? "" : "\n") render_list_item(today ": " REC_TEXT[r])
  }
  if (!pd_tsec_line["Change log"]) fail("the task record has no Change log section.")
  append_lines(pd_tsec_end["Change log"], out)
  note(doc_display ": added " REC_N " change log entr" (REC_N == 1 ? "y" : "ies") ".")
}

function get_field(    k, f) {
  k = task + 0
  f = pick(arg1, pd_task_fields)
  if (!pd_t_seen[k] || f == "") fail("the task record has no task " task " field \"" arg1 "\".")
  print pd_t_field[k, f]
  no_emit = 1
}

# ---------------------------------------------------------------------------------------------
# Implementation notes.

function notes_command(    kind, heading, body) {
  if (cmd != "add") fail("unknown command \"" cmd "\" for notes.")
  kind = pick(arg1, notes_kinds())
  if (kind == "") fail("unknown note kind \"" arg1 "\". Use " list_words(tolower(notes_kinds())) ".")
  if (N == 0) load_new(pd_marker("notes") "\n# " sprintf(pd_title["notes"], plan_id))
  require_v1()
  parse_records("", 0)
  body = REC_TEXT[1]
  check_text(body, "The note", 3)
  heading = "## " (task != "" ? "Task " task " " : "") kind " (" today ")"
  insert_after(last_line(), heading "\n\n" body)
  note(doc_display ": added \"" substr(heading, 4) "\".")
}

function notes_kinds() {
  return "Stubs and tests|Implementation|Revision|Verification|Justification|Developer decision|Checkpoint|Observation"
}

# ---------------------------------------------------------------------------------------------
# Architecture decisions.

function architecture_sections() {
  return "Sources of truth|Approved decisions|Ownership and lifetime model|Trade-offs|" \
    "Earlier decisions replaced or extended|Details left to later stages|Items for the developer|Re-runs"
}

function architecture_command(    items, n, i, text, k) {
  if (cmd == "create") {
    if (N > 0) fail(doc_display " already exists.")
    text = pd_marker("architecture") "\n# " sprintf(pd_title["architecture"], plan_id)
    n = split(architecture_sections(), items, "|")
    for (i = 1; i <= n; i++) text = text "\n\n## " items[i] "\n\n" (items[i] == "Re-runs" ? "None." : PD_FILL)
    load_new(text)
    note(doc_display ": created. Replace each \"" PD_FILL "\" line with the section text, or with \"None.\".")
    return
  }
  require_v1()
  if (cmd != "add-rerun") fail("unknown command \"" cmd "\" for architecture.")
  parse_records("", 0)
  check_text(REC_TEXT[1], "The re-run entry", 4)
  for (k = 1; k <= h2_count; k++) if (h2_text[k] == "Re-runs") break
  if (k > h2_count) fail("the document has no Re-runs section.")
  text = "### Re-run (" today ")\n\n" REC_TEXT[1]
  if (h3_count[k] == 0 && none_in_h2(k)) replace_line(none_in_h2(k), text)
  else insert_after(h2_end[k], text)
  note(doc_display ": added a re-run entry.")
}

# Returns the line of a "None." paragraph that directly follows a level 2 heading, or 0.
function none_in_h2(k,    i) {
  for (i = h2_line[k] + 1; i <= h2_end[k]; i++) {
    if (L[i] ~ /^[ \t]*$/) continue
    return pd_trim(L[i]) == "None." ? i : 0
  }
  return 0
}

# ---------------------------------------------------------------------------------------------
# Grill record.

function grill_sections() {
  return "Decisions|Open Decisions from AGENTS.md|Contradictions Found|Open Questions|" \
    "Deferred / Out of Scope|Answered From the Repository|Recommended Changes for the plan-composer"
}

function grill_command(    items, n, i, text, k) {
  if (cmd == "start-session") {
    if (N == 0) load_new(pd_marker("grill") "\n# " sprintf(pd_title["grill"], plan_id))
    require_v1()
    if (h2_count > 0 && h2_text[h2_count] == "Session " today) fail("a session dated " today " exists. Add to it instead.")
    text = "## Session " today
    n = split(grill_sections(), items, "|")
    for (i = 1; i <= n; i++) text = text "\n\n### " items[i] "\n\nNone."
    insert_after(last_line(), text)
    note(doc_display ": started session " today ".")
    return
  }
  require_v1()
  if (cmd != "add") fail("unknown command \"" cmd "\" for grill.")
  grill_add()
}

function grill_add(    kind, k, j, keys, r, out, header, sub_name, n, value, upd, id_next, ids) {
  kind = pick(arg1, "decision|open-decision|contradiction|question|deferred|answered|change")
  if (kind == "") fail("unknown grill item \"" arg1 "\". Use decision, open-decision, contradiction, question, deferred, answered, or change.")
  k = h2_count
  if (k == 0 || h2_text[k] !~ "^Session " PD_DATE_RE "$") fail("the record has no session. Start one with \"start-session\".")
  sub_name = kind == "decision" ? "Decisions" : kind == "open-decision" ? "Open Decisions from AGENTS.md" \
    : kind == "contradiction" ? "Contradictions Found" : kind == "question" ? "Open Questions" \
    : kind == "deferred" ? "Deferred / Out of Scope" : kind == "answered" ? "Answered From the Repository" \
    : "Recommended Changes for the plan-composer"
  for (j = 1; j <= h3_count[k]; j++) if (h3_text[k, j] == sub_name) break
  if (j > h3_count[k]) fail("the latest session has no \"" sub_name "\" subsection.")
  out = ""
  ids = ""
  if (kind == "decision" || kind == "open-decision") {
    keys = kind == "decision" ? "Question|Decision|Rationale|Plan section" : "Entry|Decision|AGENTS.md update"
    parse_records(keys, 1)
    id_next = 0
    for (n = 1; n <= decision_count; n++) if (decision_ids[n] ~ /^D[1-9][0-9]*$/ && substr(decision_ids[n], 2) + 0 > id_next) id_next = substr(decision_ids[n], 2) + 0
    for (r = 1; r <= REC_N; r++) {
      require_fields(r, keys, kind == "decision" ? "decision" : "open decision")
      if (kind == "decision") {
        id_next++
        out = out (out == "" ? "" : "\n") "| D" id_next " | " render_cell(field(r, "Question")) " | " render_cell(field(r, "Decision")) \
          " | " render_cell(field(r, "Rationale")) " | " render_cell(field(r, "Plan section")) " |"
        ids = ids (ids == "" ? "" : ", ") "D" id_next
      } else {
        upd = pick(field(r, "AGENTS.md update"), "Yes|No")
        if (upd == "") fail("open decision " r " needs \"agents.md update: yes\" or \"agents.md update: no\".")
        out = out (out == "" ? "" : "\n") "| " render_cell(field(r, "Entry")) " | " render_cell(field(r, "Decision")) " | " upd " |"
      }
    }
    header = kind == "decision" ? "| ID | Question | Decision | Rationale | Plan section affected |\n|----|----------|----------|-----------|-----------------------|" \
      : "| AGENTS.md entry | Decision, or \"still open\" | Requires an AGENTS.md update? |\n|-----------------|---------------------------|-------------------------------|"
    add_to_section(h3_none[k, j], h3_end[k, j], h3_none[k, j] ? header "\n" out : out, 0)
  } else {
    parse_records("", 1)
    for (r = 1; r <= REC_N; r++) {
      check_text(REC_TEXT[r], "Item " r, 7)
      out = out (out == "" ? "" : "\n") render_list_item(REC_TEXT[r])
    }
    add_to_section(h3_none[k, j], h3_end[k, j], out, 0)
  }
  note(doc_display ": added " REC_N " item" (REC_N == 1 ? "" : "s") " to \"" sub_name "\"" (ids != "" ? ": " ids : "") ".")
}

# ---------------------------------------------------------------------------------------------
# Plan.

function plan_sections() {
  return "1. Summary|2. Scope and Non-goals|3. Changes to Current Behavior|4. Specification|5. Errors|" \
    "6. Security and Resource Limits|7. AGENTS.md Impact|8. Implementation Tasks|9. Acceptance Criteria and Tests|" \
    "10. Open Questions|11. Review Disposition|12. Revision History"
}

function plan_command() {
  if (cmd == "create") { plan_create(); return }
  require_v1()
  if (cmd == "set-status") plan_set_status()
  else if (cmd == "add-revision") plan_add_revision()
  else if (cmd == "set-disposition") plan_set_disposition()
  else fail("unknown command \"" cmd "\" for plan.")
}

function plan_create(    draft, i, items, n, text, t, h, start) {
  if (N > 0 && pd_marker_seen["plan"]) fail(doc_display " is already a version 1 plan.")
  t = title
  draft = ""
  start = 1
  if (N > 0) {
    for (i = 1; i <= N; i++) {
      if (t == "" && match(L[i], /^#[ \t]+(.+)$/, h)) { t = pd_trim(h[1]); start = i + 1; break }
      if (L[i] ~ /[^ \t]/) break
    }
    for (i = start; i <= N; i++) {
      if (match(L[i], /^(#{1,6})([ \t].*)$/, h)) draft = draft "\n" substr("######", 1, length(h[1]) + 2 > 6 ? 6 : length(h[1]) + 2) h[2]
      else draft = draft "\n" L[i]
    }
    draft = strip_blank_edges(substr(draft, 2))
  }
  if (t == "") fail("give the plan a title with --title.")
  sub(/^Plan [^ ]+:[ \t]*/, "", t)
  text = pd_marker("plan") "\n# Plan " plan_id ": " t "\n\n- **Target version:** " target_version \
    "\n- **Status:** Draft\n- **Dependencies:** " PD_FILL
  n = split(plan_sections(), items, "|")
  for (i = 1; i <= n; i++) text = text "\n\n## " items[i] "\n\n" (i >= 10 ? "None." : PD_FILL)
  if (draft != "") text = text "\n\n## Appendix A: Developer Draft\n\nThe developer's draft as written before the first revision. Its headings were moved down two levels.\n\n" draft
  N = 0
  delete REPL; delete REPL_SET; delete INS
  load_new(text)
  note(doc_display ": created" (draft != "" ? " from the draft, which is now Appendix A" : "") ". Replace each \"" PD_FILL "\" line.")
}

function plan_set_status(    st) {
  st = pick(arg1, pd_plan_statuses)
  if (st == "") fail("unknown status \"" arg1 "\". Use " list_words(pd_plan_statuses) ".")
  if (st == "Approved" && (!aux_v1["plan-review"] || pd_overall_raw != "Go")) {
    fail("a plan is Approved only when the overall verdict of its version 1 review document is Go.")
  }
  if (!pd_ph_line["Status"]) fail("the plan has no Status field.")
  replace_line(pd_ph_line["Status"], "- **Status:** " st)
  note(doc_display ": the status is " st ".")
}

function plan_add_revision(    n, k, text) {
  parse_records("", 0)
  check_text(REC_TEXT[1], "The revision entry", 7)
  n = 0
  for (k = 1; k <= revision_count; k++) if (revision_numbers[k] > n) n = revision_numbers[k]
  n++
  text = render_list_item("**Revision " n " (" today ").** " REC_TEXT[1])
  if (!pd_psec_line["12. Revision History"]) fail("the plan has no \"12. Revision History\" section.")
  add_to_section(revision_none, pd_psec_end["12. Revision History"], text, 0)
  note(doc_display ": added revision " n ".")
}

function plan_set_disposition(    id, d, row, u, header, at) {
  id = arg1
  if (!aux_v1["plan-review"]) fail("dispositions need a version 1 review document.")
  u = pd_id_unit("plan-review", id)
  if (u == "" || !pd_f_seen[id]) fail("the review document has no finding " id ".")
  d = pick(arg2, "Accepted|Accepted in part|Rejected|Needs developer")
  if (d == "") fail("unknown disposition \"" arg2 "\". Use \"Accepted\", \"Accepted in part\", \"Rejected\", or \"Needs developer\".")
  parse_records("", 0)
  check_text(REC_TEXT[1], "The justification", 7)
  row = "| " id " | " pd_f_sev[id] " | " render_cell(pd_f_title[id]) " | " d " | " render_cell(REC_TEXT[1]) " |"
  if (!pd_psec_line["11. Review Disposition"]) fail("the plan has no \"11. Review Disposition\" section.")
  if (disposition_row[id]) replace_line(disposition_row[id], row)
  else if (disposition_none) {
    header = "| Finding | Severity | Title | Disposition | Justification or plan section changed |\n" \
      "|---------|----------|-------|-------------|---------------------------------------|"
    replace_line(disposition_none, header "\n" row)
  } else {
    at = pd_psec_end["11. Review Disposition"]
    append_lines(at, row)
  }
  note(doc_display ": " id " is " d ".")
}

# ---------------------------------------------------------------------------------------------
# Checks.

function check(    k) {
  if (N == 0) { pd_error(0, "The document is empty."); report(); return }
  if (pd_marker_seen[type]) {
    if (pd_is_review[type]) { pd_finish_reviews(); check_review() }
    else if (type == "tasks") check_tasks()
    else if (type == "plan") check_plan()
    else check_outline()
    if (pd_fill_lines[type] != "") pd_error(0, "Placeholders \"" PD_FILL "\" remain on lines " pd_fill_lines[type] ".")
  }
  report()
}

function report(    i) {
  for (i = 1; i <= pd_error_count; i++) print pd_errors[i]
  if (pd_error_count > 0) failed = 1
}

function expect_title(text) {
  if (pd_title_text[type] != text && title_text != text) pd_error(0, "The title must be \"# " text "\".")
}

function check_review(    k, u, i, kind, subs, n, j, id, st, open_set, oc, r, rid, items, c, f, missing) {
  expect_title(sprintf(pd_title[type], plan_id))
  if (type == "plan-review") {
    if (!pd_overall_line) pd_error(0, "The \"**Overall verdict:**\" line is missing.")
    else if (!pd_in_list(pd_overall_raw, "Pending|Pending architecture review|Pending security review|Go|No-go")) {
      pd_error(pd_overall_line, "The overall verdict \"" pd_overall_raw "\" is not valid.")
    }
    if (pd_section_seq[1] != "P" || pd_section_seq[2] != "A" || pd_section_seq[3] != "S" || pd_section_count != 3) {
      pd_error(0, "The sections must be \"## Plan Review\", \"## Architecture Review\", and \"## Security Review\", in that order.")
    }
  }
  for (k = 1; k <= pd_unit_count; k++) {
    u = pd_units[k]
    kind = pd_kind(type, u)
    delete st
    for (i = 1; i <= pd_rounds[u]; i++) {
      if (pd_rnum[u, i] != i) pd_error(pd_rline[u, i], "This round of " pd_unit_label(type, u) " must be round " i ".")
      if (!pd_vline[u, i]) pd_error(pd_rline[u, i], "The round has no verdict line.")
      if (pd_verdict[u, i] == "PENDING") {
        pd_error(pd_rline[u, i], "Round " i " of " pd_unit_label(type, u) " has no verdict yet." \
          (i < pd_rounds[u] ? " Only the latest round may be open." : ""))
      }
      n = split(pd_subs[kind], subs, "|")
      for (j = 1; j <= n; j++) {
        if (pd_sub_seq[u, i, j] != subs[j]) {
          pd_error(pd_rline[u, i], "The subsections of the round must be " list_words(pd_subs[kind]) ", in that order.")
          break
        }
      }
      # Rows of the round must cover exactly the findings that were open when it started.
      for (j = 1; j <= pd_srow_count[u, i]; j++) {
        rid = pd_srow_id[u, i, j]
        if (!pd_f_seen[rid] || pd_f_unit[rid] != u || pd_f_round[rid] >= i) {
          pd_error(pd_srow_line[u, i, rid], "Finding " rid " is not an earlier finding of " pd_unit_label(type, u) ".")
        }
        if (!pd_status_ok[pd_srow_status[u, i, rid]] && index(pd_srow_status[u, i, rid], PD_FILL) == 0) {
          pd_error(pd_srow_line[u, i, rid], "The status \"" pd_srow_status[u, i, rid] "\" is not valid.")
        }
      }
      missing = ""
      for (id in st) if (pd_is_open(st[id]) && !pd_srow_seen[u, i, id]) missing = missing (missing == "" ? "" : ", ") id
      if (missing != "") pd_error(pd_rline[u, i], "The Earlier findings table has no row for " missing ".")
      for (j = 1; j <= pd_srow_count[u, i]; j++) {
        rid = pd_srow_id[u, i, j]
        if (pd_status_ok[pd_srow_status[u, i, rid]]) st[rid] = pd_srow_status[u, i, rid]
      }
      for (j = 1; j <= pd_fcount_round[u, i]; j++) {
        id = pd_f_in_round[u, i, j]
        if (id != pd_id_prefix(type, u, i) j) {
          pd_error(pd_f_line[id], "This finding must have the ID " pd_id_prefix(type, u, i) j ".")
        }
        st[id] = "Open"
        c = split(pd_fields[kind], items, "|")
        if (pd_f_field_seq[id] != pd_fields[kind]) pd_error(pd_f_line[id], "Finding " id " must have the fields " list_words(pd_fields[kind]) ", in that order.")
        for (f = 1; f <= c; f++) if (pd_trim(pd_f_field[id, items[f]]) == "" && pd_f_field_seq[id] == pd_fields[kind]) pd_error(pd_f_line[id], "Finding " id " has an empty \"" items[f] "\" field.")
        if (type == "final-review" && pd_f_field_seq[id] == pd_fields[kind] && !pd_in_list(pd_trim(pd_f_field[id, "Area"]), pd_final_area_list)) {
          pd_error(pd_f_line[id], "Finding " id " has an unknown area.")
        }
      }
      if (pd_verdict[u, i] == "GO") {
        oc = 0
        for (id in st) {
          if (pd_is_open(st[id]) && (type == "code-review" || pd_sev_rank[pd_f_sev[id]] <= 2)) oc++
        }
        if (oc > 0) pd_error(pd_vline[u, i], "The verdict is Go, but " oc " blocking finding(s) are open.")
        if (pd_questions[u, i] > 0) pd_error(pd_vline[u, i], "The verdict is Go, but the round lists open questions.")
      }
    }
  }
}

function check_tasks(    k, n, items, c, j, f, deps, parts, i, prev) {
  expect_title(sprintf(pd_title["tasks"], plan_id))
  if (pd_tsec_seq[1] != "Progress values" || pd_tsec_seq[2] != "Summary" || pd_tsec_seq[3] != "Change log") {
    pd_error(0, "The record must start with the sections \"Progress values\", \"Summary\", and \"Change log\".")
  }
  if (pd_t_count == 0) pd_error(0, "The record has no task.")
  prev = 0
  for (k = 1; k <= pd_t_count; k++) {
    n = pd_t_order[k]
    if (n != prev + 1) pd_error(pd_t_line[n], "Task " n " must be task " prev + 1 ".")
    prev = n
    if (pd_t_fseq[n] != pd_task_fields) pd_error(pd_t_line[n], "Task " n " must have the fields " list_words(pd_task_fields) ", in that order.")
    split("Stub and tests|Implementation|Review|Revision", items, "|")
    for (j = 1; j <= 4; j++) {
      f = items[j]
      if (pd_t_fline[n, f] && !pd_in_list(pd_t_field[n, f], pd_progress_values[f])) {
        pd_error(pd_t_fline[n, f], "\"" f "\" must be " list_words(pd_progress_values[f]) ".")
      }
    }
    deps = pd_t_field[n, "Dependencies"]
    if (pd_t_fline[n, "Dependencies"] && deps != "None") {
      c = split(deps, parts, /[ \t]*,[ \t]*/)
      for (i = 1; i <= c; i++) {
        if (parts[i] !~ /^[1-9][0-9]*$/ || parts[i] + 0 >= n) {
          pd_error(pd_t_fline[n, "Dependencies"], "Dependencies must be \"None\" or numbers of earlier tasks.")
          break
        }
      }
    }
  }
}

function check_plan(    items, n, i, k, id, header, st) {
  if (pd_title_text["plan"] !~ "^Plan " plan_id ": .+") pd_error(pd_title_line["plan"], "The title must be \"# Plan " plan_id ": <title>\".")
  if (pd_ph_seq[1] != "Target version" || pd_ph_seq[2] != "Status" || pd_ph_seq[3] != "Dependencies") {
    pd_error(0, "The plan must start with the fields \"Target version\", \"Status\", and \"Dependencies\", in that order.")
  }
  if (!pd_in_list(pd_ph_value["Status"], pd_plan_statuses)) {
    pd_error(pd_ph_line["Status"], "The status must be " list_words(pd_plan_statuses) ".")
  }
  n = split(plan_sections(), items, "|")
  for (i = 1; i <= pd_psec_count; i++) {
    if (i <= n && pd_psec_seq[i] != items[i]) {
      pd_error(pd_psec_line[pd_psec_seq[i]], "Section " i " must be \"## " items[i] "\".")
      break
    }
    if (i > n && pd_psec_seq[i] !~ /^Appendix [A-Z]: .+/) {
      pd_error(pd_psec_line[pd_psec_seq[i]], "Only \"## Appendix <letter>: <title>\" sections may follow the Revision History.")
    }
  }
  if (pd_psec_count < n) pd_error(0, "The plan must have the sections " list_words(plan_sections()) ".")
  for (k = 1; k <= revision_count; k++) {
    if (revision_numbers[k] != k) pd_error(revision_line[k], "This entry must be revision " k ".")
  }
  for (k = 1; k <= disposition_count; k++) {
    id = disposition_id[k]
    if (disposition_cells[k] != 5) pd_error(disposition_line[k], "A disposition row must have five cells.")
    else if (!pd_in_list(disposition_value[k], "Accepted|Accepted in part|Rejected|Needs developer")) {
      pd_error(disposition_line[k], "The disposition \"" disposition_value[k] "\" is not valid.")
    }
    if (aux_v1["plan-review"] && !pd_f_seen[id]) pd_error(disposition_line[k], "The review document has no finding " id ".")
  }
  st = pd_ph_value["Status"]
  if (aux_v1["plan-review"] && (st == "Ready for review" || st == "Approved")) {
    pd_finish_reviews()
    for (k = 1; k <= pd_f_count; k++) {
      id = pd_fids[k]
      if (pd_is_open(pd_f_status[id]) && !disposition_row[id]) {
        pd_error(pd_psec_line["11. Review Disposition"], "Open review finding " id " has no disposition.")
      }
    }
  }
  if (st == "Approved" && aux_v1["plan-review"] && pd_overall_raw != "Go") {
    pd_error(pd_ph_line["Status"], "The plan is Approved, but the overall review verdict is \"" pd_overall_raw "\".")
  }
}

function check_outline(    t, items, n, i, k, j, sections, ok, expect_rows, prev, d) {
  expect_title(sprintf(pd_title[type], plan_id))
  if (type == "architecture") {
    n = split(architecture_sections(), items, "|")
    ok = (h2_count == n)
    for (i = 1; ok && i <= n; i++) if (h2_text[i] != items[i]) ok = 0
    if (!ok) pd_error(0, "The sections must be " list_words(architecture_sections()) ", in that order.")
    for (k = 1; k <= h2_count; k++) {
      if (h2_text[k] != "Re-runs") continue
      for (j = 1; j <= h3_count[k]; j++) {
        if (h3_text[k, j] !~ "^Re-run \\(" PD_DATE_RE "\\)$") pd_error(h3_line[k, j], "Re-run entries must be \"### Re-run (<YYYY-MM-DD>)\".")
      }
    }
    return
  }
  if (type == "notes") {
    for (k = 1; k <= h2_count; k++) {
      if (h2_text[k] !~ "^(Task [1-9][0-9]* )?(" notes_kinds() ") \\(" PD_DATE_RE "\\)$") {
        pd_error(h2_line[k], "A note heading must be \"## [Task <n> ]<kind> (<YYYY-MM-DD>)\". Add notes with \"philios-doc notes add\".")
      }
    }
    return
  }
  # Grill record.
  n = split(grill_sections(), items, "|")
  if (h2_count == 0) pd_error(0, "The record has no session.")
  for (k = 1; k <= h2_count; k++) {
    if (h2_text[k] !~ "^Session " PD_DATE_RE "$") pd_error(h2_line[k], "A session heading must be \"## Session <YYYY-MM-DD>\".")
    ok = (h3_count[k] == n)
    for (j = 1; ok && j <= n; j++) if (h3_text[k, j] != items[j]) ok = 0
    if (!ok) pd_error(h2_line[k], "The session must have the subsections " list_words(grill_sections()) ", in that order.")
  }
  prev = 0
  for (d = 1; d <= decision_count; d++) {
    if (decision_ids[d] != "D" (prev + 1)) pd_error(decision_line[d], "This decision must have the ID D" prev + 1 ".")
    prev++
  }
}
