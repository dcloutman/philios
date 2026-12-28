# Defines version 1 of the Philios workflow document format. philios-doc writes and checks the
# documents with these definitions, and philios-extract-verdicts reads them. Load this file with
# "gawk -f" before the program that uses it, and call pd_setup() in a BEGIN rule.
#
# Every version 1 document starts with the marker line "<!-- philios-doc: <type> v1 -->". The
# types are plan, grill, plan-review, tasks, architecture, notes, code-review, security-review,
# and final-review. A line that contains PD_FILL marks text that an agent must still write.
#
# Review documents share one model. A review "unit" is one reviewer's series of rounds: the
# Plan (P), Architecture (A), and Security (S) sections of a plan review, one task (T<n>) of the
# code review, the security review (SEC), or the final review (FIN). Each round has a verdict
# line, an "Earlier findings" table, a "Findings" list, an open questions list, and prose
# subsections. Every finding has an ID such as P2.1, T3.2.1, SEC1.4, or FIN2.3. A finding is open
# until a later round of its unit records a status other than "Unresolved" or "Partially
# resolved" for it.
#
# All names start with "pd_" or "PD_", because awk has one global namespace. Membership is tested
# with separate flag arrays instead of a negated "in" test, because a negated "in" test made gawk
# 5.2.1 abort with a double free.

function pd_setup(    i, n, list) {
  PD_FILL = "<!-- philios-doc: fill -->"
  PD_DATE_RE = "[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]"

  n = split("plan grill plan-review tasks architecture notes code-review security-review final-review", list, " ")
  for (i = 1; i <= n; i++) pd_known_type[list[i]] = 1
  pd_is_review["plan-review"] = pd_is_review["code-review"] = 1
  pd_is_review["security-review"] = pd_is_review["final-review"] = 1

  pd_title["plan-review"] = "Review of Plan %s"
  pd_title["code-review"] = "Code Review of Plan %s"
  pd_title["security-review"] = "Security Review of Plan %s"
  pd_title["final-review"] = "Final Code Review of Plan %s"
  pd_title["tasks"] = "Implementation Tasks for Plan %s"
  pd_title["notes"] = "Implementation Notes for Plan %s"
  pd_title["architecture"] = "Architecture Decisions for Plan %s"
  pd_title["grill"] = "Grill Record for Plan %s"

  pd_sev_rank["Critical"] = 1; pd_sev_rank["High"] = 2; pd_sev_rank["Medium"] = 3; pd_sev_rank["Low"] = 4
  pd_sev_name[1] = "Critical"; pd_sev_name[2] = "High"; pd_sev_name[3] = "Medium"; pd_sev_name[4] = "Low"
  pd_status_ok["Resolved"] = pd_status_ok["Partially resolved"] = 1
  pd_status_ok["Unresolved"] = pd_status_ok["Withdrawn"] = 1

  pd_section_name["P"] = "Plan"; pd_section_name["A"] = "Architecture"; pd_section_name["S"] = "Security"
  pd_section_key["Plan"] = "P"; pd_section_key["Architecture"] = "A"; pd_section_key["Security"] = "S"

  # Subsections of a round, in order. The key is the unit kind returned by pd_kind().
  pd_subs["P"] = "Earlier findings|Findings|Open questions for the developer|Notes for the secondary reviewers|Areas reviewed"
  pd_subs["A"] = "Earlier findings|Findings|Open questions for the developer|Notes for the security reviewer|Areas reviewed"
  pd_subs["S"] = "Earlier findings|Findings|Open questions for the developer|Key assumptions|Areas reviewed"
  pd_subs["code-review"] = "Earlier findings|Findings|Open questions for the developer|Verification"
  pd_subs["security-review"] = "Earlier findings|Findings|Open questions for the developer|Audit scope|Verification"
  pd_subs["final-review"] = "Earlier findings|Findings|Open questions for the developer|Style guide adherence|" \
    "Pointer and memory safety|Correctness and logic|Performance and efficiency|Security considerations|" \
    "Documentation and comments|Testing and validation|Scope adherence"

  # Fields of a finding, in order. Every field is required.
  pd_fields["P"] = "Plan reference|Problem|Recommendation"
  pd_fields["A"] = "Plan reference|Problem|Impact|Recommendation"
  pd_fields["S"] = "Plan reference|Rule|Security impact|Recommendation"
  pd_fields["code-review"] = "Location|Problem|Required change"
  pd_fields["security-review"] = "Tasks|Location|Rule|Security impact|Remediation"
  pd_fields["final-review"] = "Tasks|Area|Location|Problem|Recommendation"
  pd_final_area_list = "Style guide adherence|Pointer and memory safety|Correctness and logic|" \
    "Performance and efficiency|Security considerations|Documentation and comments|" \
    "Testing and validation|Scope adherence"

  # Implementation task record.
  pd_task_fields = "Plan references|Dependencies|Scope|Implementation objective|Stub and unit-test work|" \
    "Acceptance criteria|Stub and tests|Implementation|Review|Revision"
  pd_task_sections = "Progress values|Summary|Change log"
  pd_progress_values["Stub and tests"] = "Pending|In progress|Done"
  pd_progress_values["Implementation"] = "Pending|In progress|Done"
  pd_progress_values["Review"] = "Pending|In progress|GO|NO-GO"
  pd_progress_values["Revision"] = "Not required|Pending|Done"

  pd_plan_statuses = "Draft|Ready for review|Blocked on developer|Approved"
}

function pd_trim(text) {
  sub(/^[ \t]+/, "", text)
  sub(/[ \t]+$/, "", text)
  return text
}

# Returns 1 when value is one of the "|"-separated entries of list.
function pd_in_list(value, list,    items, n, i) {
  n = split(list, items, "|")
  for (i = 1; i <= n; i++) if (items[i] == value) return 1
  return 0
}

# Returns the type named by a marker line, or "" when the line is not a version 1 marker.
function pd_marker_type(line,    m) {
  sub(/\r$/, "", line)
  if (match(line, /^<!-- philios-doc: ([a-z-]+) v1 -->$/, m) && pd_known_type[m[1]]) return m[1]
  return ""
}

function pd_marker(t) { return "<!-- philios-doc: " t " v1 -->" }

# Returns the unit kind that selects the subsections and finding fields of unit u of type t.
function pd_kind(t, u) { return t == "plan-review" ? u : t }

function pd_round_level(t) { return t == "plan-review" ? 3 : 2 }

function pd_verdict_label(t, u) {
  return t == "plan-review" ? pd_section_name[u] " verdict" : "Verdict"
}

# Converts a verdict token (PENDING, GO, or NO-GO) to the text a document of type t uses.
function pd_verdict_text(t, token) {
  if (t != "plan-review") return token
  return token == "GO" ? "Go" : token == "NO-GO" ? "No-go" : "Pending"
}

# Converts verdict text to a token, or returns "" when the text is not a verdict.
function pd_verdict_token(text) {
  text = pd_trim(text)
  if (text == "Pending" || text == "PENDING") return "PENDING"
  if (text == "Go" || text == "GO") return "GO"
  if (text == "No-go" || text == "NO-GO") return "NO-GO"
  return ""
}

# Returns the ID prefix of the findings of round number round in unit u.
function pd_id_prefix(t, u, round) {
  if (t == "code-review") return u "." round "."
  return u round "."
}

# Returns the unit of a finding ID of type t, or "" when the ID is malformed. Sets pd_id_round
# and pd_id_index.
function pd_id_unit(t, id,    m) {
  if (t == "plan-review" && match(id, /^([PAS])([1-9][0-9]*)\.([1-9][0-9]*)$/, m)) {
    pd_id_round = m[2] + 0; pd_id_index = m[3] + 0; return m[1]
  }
  if (t == "code-review" && match(id, /^(T[1-9][0-9]*)\.([1-9][0-9]*)\.([1-9][0-9]*)$/, m)) {
    pd_id_round = m[2] + 0; pd_id_index = m[3] + 0; return m[1]
  }
  if (t == "security-review" && match(id, /^SEC([1-9][0-9]*)\.([1-9][0-9]*)$/, m)) {
    pd_id_round = m[1] + 0; pd_id_index = m[2] + 0; return "SEC"
  }
  if (t == "final-review" && match(id, /^FIN([1-9][0-9]*)\.([1-9][0-9]*)$/, m)) {
    pd_id_round = m[1] + 0; pd_id_index = m[2] + 0; return "FIN"
  }
  return ""
}

function pd_unit_label(t, u) {
  if (t == "plan-review") return "the " pd_section_name[u] " Review"
  if (t == "code-review") return "task " substr(u, 2)
  return t == "security-review" ? "the security review" : "the final code review"
}

function pd_is_open(status) {
  return status == "Open" || status == "Unresolved" || status == "Partially resolved"
}

# Splits a Markdown table row into pd_cells[1..n] and returns n. Escaped pipes stay in the cells.
function pd_table_cells(line,    text, n, i, parts) {
  delete pd_cells
  text = pd_trim(line)
  if (text !~ /^\|.*\|$/) return 0
  gsub(/\\\|/, "\001", text)
  text = substr(text, 2, length(text) - 2)
  n = split(text, parts, "|")
  for (i = 1; i <= n; i++) {
    pd_cells[i] = pd_trim(parts[i])
    gsub(/\001/, "\\|", pd_cells[i])
  }
  return n
}

function pd_error(nr, message) {
  pd_errors[++pd_error_count] = (pd_error_file != "" ? pd_error_file ": " : "") (nr > 0 ? "line " nr ": " : "") message
}

# Starts the model of one document. Call it before the first line of each document. Units of
# different review types have different names, so one model can hold several documents.
function pd_begin(t, file) {
  pd_type = t
  pd_error_file = file
  pd_cur_unit = ""
  pd_cur_round = 0
  pd_cur_sub = ""
  pd_cur_kind = ""
  pd_cur_section = ""
  pd_cur_task = ""
  pd_cur_tsec = ""
  pd_cur_psec = ""
  pd_in_header = 1
  pd_present[t] = 1
  pd_marker_seen[t] = 0
}

# Adds line number nr of the current document to the model.
function pd_scan(line, nr) {
  sub(/\r$/, "", line)
  if (nr == 1) {
    pd_marker_seen[pd_type] = (pd_marker_type(line) == pd_type)
    if (!pd_marker_seen[pd_type]) pd_error(1, "The first line must be \"" pd_marker(pd_type) "\".")
    return
  }
  if (index(line, PD_FILL)) {
    pd_fill_lines[pd_type] = pd_fill_lines[pd_type] (pd_fill_lines[pd_type] == "" ? "" : ", ") nr
    if (pd_cur_unit != "") pd_fill_count[pd_cur_unit, pd_cur_round]++
  }
  if (pd_is_review[pd_type]) pd_scan_review(line, nr)
  else if (pd_type == "tasks") pd_scan_tasks(line, nr)
  else if (pd_type == "plan") pd_scan_plan(line, nr)
  if (line ~ /[^ \t]/) pd_last_text_line[pd_type] = nr
}

function pd_start_round(u, number, date, nr,    i) {
  if (!pd_unit_seen[u]) { pd_unit_seen[u] = 1; pd_units[++pd_unit_count] = u }
  i = ++pd_rounds[u]
  pd_rnum[u, i] = number
  pd_rdate[u, i] = date
  pd_rline[u, i] = nr
  pd_rend[u, i] = nr
  pd_verdict[u, i] = ""
  pd_vline[u, i] = 0
  pd_questions[u, i] = 0
  pd_srow_count[u, i] = 0
  pd_fcount_round[u, i] = 0
  pd_sub_count[u, i] = 0
  pd_fill_count[u, i] = 0
  pd_cur_unit = u
  pd_cur_round = i
  pd_cur_sub = ""
  pd_cur_kind = ""
}

function pd_scan_review(line, nr,    h, level, text, m, u, i, kind, n, id) {
  level = match(line, /^(#+)[ \t]+(.*)$/, h) ? length(h[1]) : 0
  text = level ? pd_trim(h[2]) : ""
  if (level == 1) {
    if (pd_title_line[pd_type]) pd_error(nr, "Only one level 1 heading is allowed.")
    pd_title_line[pd_type] = nr
    pd_title_text[pd_type] = text
    return
  }
  if (pd_type == "plan-review") {
    if (pd_cur_section == "" && match(line, /^\*\*Overall verdict:\*\* (.*)$/, m)) {
      pd_overall_raw = pd_trim(m[1]); pd_overall_line = nr; return
    }
    if (level == 2) {
      pd_cur_unit = ""; pd_cur_round = 0; pd_cur_sub = ""
      if (match(text, /^(Plan|Architecture|Security) Review$/, m)) {
        pd_cur_section = pd_section_key[m[1]]
        if (pd_section_line[pd_cur_section]) pd_error(nr, "The section \"" text "\" appears twice.")
        pd_section_line[pd_cur_section] = nr
        pd_section_end[pd_cur_section] = nr
        pd_section_seq[++pd_section_count] = pd_cur_section
      } else {
        pd_cur_section = "?"
        pd_error(nr, "Unexpected heading \"" text "\".")
      }
      return
    }
    if (pd_cur_section != "" && pd_cur_section != "?" && line ~ /[^ \t]/) pd_section_end[pd_cur_section] = nr
    if (level == 3) {
      if (pd_cur_section != "" && pd_cur_section != "?" && match(text, "^Round ([1-9][0-9]*) \\((" PD_DATE_RE ")\\)$", m)) {
        pd_start_round(pd_cur_section, m[1] + 0, m[2], nr)
      } else {
        pd_cur_unit = ""; pd_cur_round = 0
        pd_error(nr, "Expected a heading \"### Round <n> (<YYYY-MM-DD>)\" inside a review section.")
      }
      return
    }
  } else if (level == 2) {
    if (pd_type == "code-review" && match(text, "^Task ([1-9][0-9]*) Round ([1-9][0-9]*) \\((" PD_DATE_RE ")\\)$", m)) {
      pd_start_round("T" m[1], m[2] + 0, m[3], nr)
    } else if (pd_type != "code-review" && match(text, "^Round ([1-9][0-9]*) \\((" PD_DATE_RE ")\\)$", m)) {
      pd_start_round(pd_type == "security-review" ? "SEC" : "FIN", m[1] + 0, m[2], nr)
    } else {
      pd_cur_unit = ""; pd_cur_round = 0
      pd_error(nr, "Unexpected heading \"" text "\".")
    }
    return
  }

  u = pd_cur_unit
  i = pd_cur_round
  if (u == "") {
    if (level) pd_error(nr, "Unexpected heading \"" text "\" outside a round.")
    return
  }
  if (line ~ /[^ \t]/) pd_rend[u, i] = nr
  kind = pd_kind(pd_type, u)

  if (level == pd_round_level(pd_type) + 1) {
    if (!pd_in_list(text, pd_subs[kind])) {
      pd_error(nr, "Unexpected subsection \"" text "\" in " pd_unit_label(pd_type, u) ".")
      pd_cur_sub = "?"; pd_cur_kind = ""
      return
    }
    if (pd_sub_line[u, i, text]) pd_error(nr, "The subsection \"" text "\" appears twice in one round.")
    pd_cur_sub = text
    pd_sub_line[u, i, text] = nr
    pd_sub_end[u, i, text] = nr
    pd_sub_seq[u, i, ++pd_sub_count[u, i]] = text
    pd_cur_kind = text == "Earlier findings" ? "earlier" : text == "Findings" ? "findings" \
      : text ~ /^Open questions/ ? "questions" : "prose"
    return
  }

  if (pd_cur_sub == "") {
    if (match(line, /^\*\*([^*]+):\*\* (.*)$/, m) && m[1] == pd_verdict_label(pd_type, u)) {
      if (pd_vline[u, i]) pd_error(nr, "The round has two verdict lines.")
      pd_vline[u, i] = nr
      pd_verdict[u, i] = pd_verdict_token(m[2])
      if (pd_verdict[u, i] == "" || pd_verdict_text(pd_type, pd_verdict[u, i]) != pd_trim(m[2])) {
        pd_error(nr, "The verdict must be " pd_verdict_text(pd_type, "PENDING") ", " pd_verdict_text(pd_type, "GO") \
          ", or " pd_verdict_text(pd_type, "NO-GO") ".")
      }
    } else if (line ~ /[^ \t]/) {
      pd_error(nr, "Only the verdict line may appear between a round heading and its first subsection.")
    }
    return
  }
  if (pd_cur_sub == "?") return
  if (line ~ /[^ \t]/) pd_sub_end[u, i, pd_cur_sub] = nr
  if (pd_trim(line) == "None.") { pd_none_line[u, i, pd_cur_sub] = nr; return }

  if (pd_cur_kind == "earlier") {
    n = pd_table_cells(line)
    if (n == 0) {
      if (line ~ /[^ \t]/) pd_error(nr, "The Earlier findings subsection may contain only its table or \"None.\".")
      return
    }
    if (pd_cells[1] == "ID" || pd_cells[1] ~ /^-+$/) return
    if (n != 3) { pd_error(nr, "An Earlier findings row must have three cells: ID, Status, and Reason."); return }
    id = pd_cells[1]
    if (pd_srow_seen[u, i, id]) pd_error(nr, "Finding " id " has two status rows in one round.")
    pd_srow_seen[u, i, id] = 1
    pd_srow_id[u, i, ++pd_srow_count[u, i]] = id
    pd_srow_line[u, i, id] = nr
    pd_srow_status[u, i, id] = pd_cells[2]
    pd_srow_reason[u, i, id] = pd_cells[3]
    return
  }
  if (pd_cur_kind == "findings") {
    if (level == pd_round_level(pd_type) + 2) {
      if (!match(text, /^([A-Z][A-Z0-9.]*) (Critical|High|Medium|Low): (.+)$/, m)) {
        pd_error(nr, "A finding heading must have the form \"<ID> <Severity>: <title>\".")
        return
      }
      id = m[1]
      if (pd_f_seen[id]) { pd_error(nr, "The finding ID " id " is used twice."); return }
      pd_f_seen[id] = 1
      pd_fids[++pd_f_count] = id
      pd_f_unit[id] = u
      pd_f_round[id] = i
      pd_f_sev[id] = m[2]
      pd_f_title[id] = m[3]
      pd_f_line[id] = nr
      pd_f_status[id] = "Open"
      pd_f_in_round[u, i, ++pd_fcount_round[u, i]] = id
      pd_cur_finding = id
      return
    }
    if (level) { pd_error(nr, "Unexpected heading \"" text "\" in the Findings subsection."); return }
    if (pd_fcount_round[u, i] == 0) {
      if (line ~ /[^ \t]/) pd_error(nr, "Text in the Findings subsection must follow a finding heading.")
      return
    }
    if (match(line, /^- \*\*([^*]+):\*\* ?(.*)$/, m)) {
      id = pd_cur_finding
      pd_f_field_seq[id] = pd_f_field_seq[id] (pd_f_field_seq[id] == "" ? "" : "|") m[1]
      pd_f_field[id, m[1]] = m[2]
    }
    return
  }
  if (pd_cur_kind == "questions") {
    if (line ~ /^- /) pd_questions[u, i]++
    return
  }
  if (pd_cur_kind == "prose" && level && level <= pd_round_level(pd_type) + 1) {
    pd_error(nr, "Prose subsections may use only headings deeper than level " pd_round_level(pd_type) + 1 ".")
  }
}

# Computes the status of every finding and the open counts of every unit. Call it after the last
# line of every review document.
function pd_finish_reviews(    k, id, u, i, r, rid, st) {
  for (k = 1; k <= pd_unit_count; k++) {
    u = pd_units[k]
    for (r = 1; r <= 4; r++) pd_open[u, pd_sev_name[r]] = 0
  }
  for (k = 1; k <= pd_unit_count; k++) {
    u = pd_units[k]
    for (i = 1; i <= pd_rounds[u]; i++) {
      for (r = 1; r <= pd_srow_count[u, i]; r++) {
        rid = pd_srow_id[u, i, r]
        st = pd_srow_status[u, i, rid]
        if (pd_f_seen[rid] && pd_status_ok[st]) pd_f_status[rid] = st
      }
    }
  }
  for (k = 1; k <= pd_f_count; k++) {
    id = pd_fids[k]
    if (pd_is_open(pd_f_status[id])) pd_open[pd_f_unit[id], pd_f_sev[id]]++
  }
}

function pd_open_high(u) { return pd_open[u, "Critical"] + pd_open[u, "High"] }
function pd_open_all(u) { return pd_open_high(u) + pd_open[u, "Medium"] + pd_open[u, "Low"] }

function pd_scan_tasks(line, nr,    h, level, text, m, n) {
  level = match(line, /^(#+)[ \t]+(.*)$/, h) ? length(h[1]) : 0
  text = level ? pd_trim(h[2]) : ""
  if (level == 1) {
    if (pd_title_line["tasks"]) pd_error(nr, "Only one level 1 heading is allowed.")
    pd_title_line["tasks"] = nr; pd_title_text["tasks"] = text
    return
  }
  if (level == 2) {
    pd_cur_task = ""
    pd_cur_tsec = ""
    if (match(text, /^Task ([1-9][0-9]*): (.+)$/, m)) {
      n = m[1] + 0
      if (pd_t_seen[n]) { pd_error(nr, "Task " n " appears twice."); return }
      pd_t_seen[n] = 1
      pd_t_order[++pd_t_count] = n
      pd_t_title[n] = m[2]
      pd_t_line[n] = nr
      pd_t_end[n] = nr
      pd_cur_task = n
    } else if (pd_in_list(text, pd_task_sections)) {
      if (pd_tsec_line[text]) pd_error(nr, "The section \"" text "\" appears twice.")
      pd_tsec_line[text] = nr
      pd_tsec_end[text] = nr
      pd_tsec_seq[++pd_tsec_count] = text
      pd_cur_tsec = text
    } else {
      pd_error(nr, "Unexpected heading \"" text "\".")
    }
    return
  }
  if (pd_cur_tsec != "" && line ~ /[^ \t]/) pd_tsec_end[pd_cur_tsec] = nr
  if (pd_cur_task == "") return
  n = pd_cur_task
  if (line ~ /[^ \t]/) pd_t_end[n] = nr
  if (level) { pd_error(nr, "Task " n " may not contain headings."); return }
  if (match(line, /^- \*\*([^*]+):\*\* ?(.*)$/, m)) {
    if (!pd_in_list(m[1], pd_task_fields)) { pd_error(nr, "Task " n " has an unknown field \"" m[1] "\"."); return }
    if (pd_t_fline[n, m[1]]) { pd_error(nr, "Task " n " has two \"" m[1] "\" fields."); return }
    pd_t_field[n, m[1]] = pd_trim(m[2])
    pd_t_fline[n, m[1]] = nr
    pd_t_fseq[n] = pd_t_fseq[n] (pd_t_fseq[n] == "" ? "" : "|") m[1]
  }
}

function pd_scan_plan(line, nr,    h, level, text, m) {
  level = match(line, /^(#+)[ \t]+(.*)$/, h) ? length(h[1]) : 0
  text = level ? pd_trim(h[2]) : ""
  if (level == 1) {
    if (pd_title_line["plan"]) pd_error(nr, "Only one level 1 heading is allowed.")
    pd_title_line["plan"] = nr; pd_title_text["plan"] = text
    return
  }
  if (level == 2) {
    pd_in_header = 0
    if (pd_psec_line[text]) pd_error(nr, "The section \"" text "\" appears twice.")
    pd_psec_seq[++pd_psec_count] = text
    pd_psec_line[text] = nr
    pd_psec_end[text] = nr
    pd_cur_psec = text
    return
  }
  if (pd_in_header) {
    if (match(line, /^- \*\*([^*]+):\*\* ?(.*)$/, m)) {
      pd_ph_seq[++pd_ph_count] = m[1]
      pd_ph_value[m[1]] = pd_trim(m[2])
      pd_ph_line[m[1]] = nr
    }
    return
  }
  if (line ~ /[^ \t]/) pd_psec_end[pd_cur_psec] = nr
}
