#!/usr/bin/env python3
"""Make TWRP start fast on a big /data.

Stock TWRP lstat()s every file in /data (451k here, ~40 s cold, twice per boot) just to show a
"backup size". This makes that walk on-demand: boot/decrypt use the filesystem's own used-size (statfs);
the exact walk runs only when the Backup page refreshes sizes or a backup starts.
usage: patch_twrp_datawalk.py <path to bootable/recovery>
Every anchor must match exactly once, otherwise nothing is written (exit 1).
"""
import sys, re, pathlib
root = pathlib.Path(sys.argv[1])
if "Full_Data_Walk" in (root / "partitions.hpp").read_text():
    print("already patched"); sys.exit(0)

def sub(path, old, new, count=1):
    p = root / path
    s = p.read_text()
    if s.count(old) != count:
        sys.exit(f"anchor mismatch in {path}: found {s.count(old)}x (wanted {count}):\n{old}")
    p.write_text(s.replace(old, new))

sub("partitions.hpp",
    "\tbool Update_Size(bool Display_Error);",
    "\tstatic bool Full_Data_Walk;   // exact /data walk only on demand (lake)\n\tbool Update_Size(bool Display_Error);")
sub("partition.cpp",
    "bool TWPartition::Update_Size(bool Display_Error) {",
    "bool TWPartition::Full_Data_Walk = false;\n\nbool TWPartition::Update_Size(bool Display_Error) {")
sub("partition.cpp",
    "\t\t\tUsed = backup_exclusions.Get_Folder_Size(Mount_Point);\n\t\t\tBackup_Size = Used;",
    "\t\t\tif (Full_Data_Walk)\n\t\t\t\tUsed = backup_exclusions.Get_Folder_Size(Mount_Point);\n\t\t\tBackup_Size = Used;")

# GUI "refreshsizes" (Backup page) -> exact walk
p = root / "gui/action.cpp"; s = p.read_text()
m = re.search(r"int GUIAction::refreshsizes\(std::string arg __unused\)\n\{.*?\n\}\n", s, re.S)
if not m or m.group(0).count("PartitionManager.Update_System_Details();") != 1:
    sys.exit("anchor mismatch: GUIAction::refreshsizes")
new = m.group(0).replace("\t} else\n\t\tPartitionManager.Update_System_Details();",
    "\t} else {\n\t\tTWPartition::Full_Data_Walk = true;\n\t\tPartitionManager.Update_System_Details();\n\t\tTWPartition::Full_Data_Walk = false;\n\t}")
if new == m.group(0): sys.exit("anchor mismatch: refreshsizes else-branch")
p.write_text(s.replace(m.group(0), new))

# Run_Backup -> exact walk before a backup starts
p = root / "partitionmanager.cpp"; s = p.read_text()
i = s.find("int TWPartitionManager::Run_Backup(bool adbbackup) {")
j = s.find("\tUpdate_System_Details();", i)
if i < 0 or j < 0 or j - i > 2500: sys.exit("anchor mismatch: Run_Backup")
s = s[:j] + "\tTWPartition::Full_Data_Walk = true;\n\tUpdate_System_Details();\n\tTWPartition::Full_Data_Walk = false;" + s[j+len("\tUpdate_System_Details();"):]
p.write_text(s)

# --- skip the per-boot fsck.f2fs of /data (~65 s on this 109 GB fs) ---
# TWRP copies the vendor fstab to /etc/additional.fstab; fs_mgr then runs fsck.f2fs because the /data line has the
# "check" flag. Drop only that token from the /data f2fs line (f2fs still replays its checkpoint at mount).
BLOCK = """
\t\t\t{
\t\t\t\t// lake: drop fs_mgr "check" for /data (a full fsck.f2fs ran on every boot, ~65 s)
\t\t\t\tstd::ifstream lk_in(additional_fstab);
\t\t\t\tstd::stringstream lk_ss;
\t\t\t\tlk_ss << lk_in.rdbuf();
\t\t\t\tlk_in.close();
\t\t\t\tstd::istringstream lk_is(lk_ss.str());
\t\t\t\tstd::string lk_out, lk_line;
\t\t\t\tbool lk_changed = false;
\t\t\t\twhile (std::getline(lk_is, lk_line)) {
\t\t\t\t\tstd::istringstream lk_ls(lk_line);
\t\t\t\t\tstd::vector<std::string> lk_f;
\t\t\t\t\tstd::string lk_w;
\t\t\t\t\twhile (lk_ls >> lk_w) lk_f.push_back(lk_w);
\t\t\t\t\tif (lk_f.size() >= 5 && lk_f[1] == "/data" && lk_f[2] == "f2fs") {
\t\t\t\t\t\tstd::istringstream lk_ts(lk_f[4]);
\t\t\t\t\t\tstd::string lk_tok, lk_nf;
\t\t\t\t\t\twhile (std::getline(lk_ts, lk_tok, ',')) {
\t\t\t\t\t\t\tif (lk_tok == "check") { lk_changed = true; continue; }
\t\t\t\t\t\t\tif (!lk_nf.empty()) lk_nf += ",";
\t\t\t\t\t\t\tlk_nf += lk_tok;
\t\t\t\t\t\t}
\t\t\t\t\t\tlk_line = lk_f[0] + " " + lk_f[1] + " " + lk_f[2] + " " + lk_f[3] + " " + lk_nf;
\t\t\t\t\t}
\t\t\t\t\tlk_out += lk_line + "\\n";
\t\t\t\t}
\t\t\t\tif (lk_changed) {
\t\t\t\t\tstd::ofstream lk_o(additional_fstab, std::ios::trunc);
\t\t\t\t\tlk_o << lk_out;
\t\t\t\t}
\t\t\t}"""
ANCHOR = "\t\t\tTWFunc::copy_file(Fstab_Filename, additional_fstab, 0600, false);"
sub("partitionmanager.cpp", ANCHOR, ANCHOR + BLOCK)
p = root / "partitionmanager.cpp"; s = p.read_text()
if "#include <fstream>" not in s:
    i = s.find("#include")
    p.write_text(s[:i] + "#include <fstream>\n#include <sstream>\n#include <vector>\n" + s[i:])
print("patched: /data walk is now on-demand; /data fsck skipped")
