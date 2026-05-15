#include "shell/shell.hpp"

#include <algorithm>
#include <cctype>
#include <functional>
#include <set>
#include <sstream>
#include <utility>

#include "shell/commands/cd.hpp"
#include "shell/commands/chdir.hpp"
#include "shell/commands/cls.hpp"
#include "shell/commands/cmd.hpp"
#include "shell/commands/color.hpp"
#include "shell/commands/date.hpp"
#include "shell/commands/dir.hpp"
#include "shell/commands/exit.hpp"
#include "shell/commands/help.hpp"
#include "shell/commands/md.hpp"
#include "shell/commands/mkdir.hpp"
#include "shell/commands/pwd.hpp"

namespace cmd {

  namespace {

    class StaticCommand : public Command {
    public:
      using Handler = std::function<std::string(Shell&, const std::vector<std::string>&)>;

      StaticCommand(std::string commandName, std::string commandDescription, Handler handler)
        : name_(std::move(commandName)), description_(std::move(commandDescription)), handler_(std::move(handler)) {}

      std::string name() const override {
        return name_;
      }

      std::string description() const override {
        return description_;
      }

      std::string execute(Shell& shell, const std::vector<std::string>& args) override {
        return handler_(shell, args);
      }

    private:
      std::string name_;
      std::string description_;
      Handler handler_;
    };

    std::string joinArgs(const std::vector<std::string>& args) {
      std::ostringstream oss;
      for (std::size_t i = 0; i < args.size(); ++i) {
        if (i > 0) {
          oss << " ";
        }
        oss << args[i];
      }
      return oss.str();
    }

    std::string genericHandler(
      const std::string& commandUpperName,
      const std::string& description,
      const std::vector<std::string>& args
    ) {
      if (!args.empty() && args[0] == "/?") {
        return commandUpperName + "\n    " + description;
      }
      return commandUpperName + "\n    " + description;
    }

  }  // namespace

  Shell::Shell()
    : defaultBackground_(0),
      defaultForeground_(15),
      background_(0),
      foreground_(15),
      activeCodePage_(437),
      dateInputMode_(false) {
    seedAssocRegistry();
    seedAttribEntries();
    registerBuiltins();
  }

  std::string Shell::bannerText() {
    return "Microsoft Windows [Version 10.0]\n"
            "(c) Microsoft Corporation. All rights reserved.\n";
  }

  std::vector<std::string> Shell::assocEntries() const {
    std::vector<std::string> rows;
    rows.reserve(assocRegistry_.size());
    for (const auto& kv : assocRegistry_) {
      rows.push_back(kv.first + "=" + kv.second);
    }
    return rows;
  }

  bool Shell::assocLookup(const std::string& extension, std::string& value) const {
    const std::string normalized = normalizeAssocExtension(extension);
    const auto it = assocRegistry_.find(normalized);
    if (it == assocRegistry_.end()) {
      return false;
    }
    value = it->second;
    return true;
  }

  void Shell::assocSet(const std::string& extension, const std::string& fileType) {
    assocRegistry_[normalizeAssocExtension(extension)] = fileType;
  }

  void Shell::assocRemove(const std::string& extension) {
    assocRegistry_.erase(normalizeAssocExtension(extension));
  }

  const std::vector<Shell::AttribEntry>& Shell::attribEntries() const {
    return attribEntries_;
  }

  int Shell::activeCodePage() const {
    return activeCodePage_;
  }

  void Shell::setActiveCodePage(int codePage) {
    activeCodePage_ = codePage;
  }

  const EmulatedClock& Shell::clock() const {
    return clock_;
  }

  EmulatedClock& Shell::clock() {
    return clock_;
  }

  void Shell::beginDateInputMode() {
    dateInputMode_ = true;
  }

  bool Shell::isDateInputMode() const {
    return dateInputMode_;
  }

  std::string Shell::execute(const std::string& input) {
    if (dateInputMode_) {
      dateInputMode_ = false;
      const std::string line = trim(input);
      if (line.empty()) {
        return {};
      }
      if (clock_.setDateFromIso(line)) {
        return {};
      }
      return "The system cannot accept the date entered.";
    }

    const std::string line = trim(input);
    if (line.empty()) {
      return {};
    }

    const std::vector<std::string> parts = splitCommand(line);
    if (parts.empty()) {
      return {};
    }

    const std::string commandName = toLowerAscii(parts[0]);
    const auto it = commands_.find(commandName);
    if (it == commands_.end()) {
      return "'" + parts[0] + "' is not recognized as an internal or external command," \
             " operable program or batch file.";
    }

    std::vector<std::string> args;
    for (std::size_t i = 1; i < parts.size(); ++i) {
      args.push_back(parts[i]);
    }
    return it->second->execute(*this, args);
  }

  std::string Shell::prompt() const {
    if (dateInputMode_) {
      return "Enter the new date: (YYYY-MM-DD)";
    }

    std::string cwd = fs_.cwd();
    if (cwd.size() > 3 && !cwd.empty() && cwd.back() == '\\') {
      cwd.pop_back();
    }
    return cwd + ">";
  }

  void Shell::setColors(int background, int foreground) {
    background_ = background;
    foreground_ = foreground;
  }

  void Shell::resetColors() {
    background_ = defaultBackground_;
    foreground_ = defaultForeground_;
  }

  int Shell::backgroundColor() const {
    return background_;
  }

  int Shell::foregroundColor() const {
    return foreground_;
  }

  int Shell::defaultBackgroundColor() const {
    return defaultBackground_;
  }

  int Shell::defaultForegroundColor() const {
    return defaultForeground_;
  }

  std::string Shell::ansiColorSequence() const {
    static const int kAnsiIndexByCmd[16] = {
      0, 4, 2, 6, 1, 5, 3, 7,
      0, 4, 2, 6, 1, 5, 3, 7
    };

    auto fgCode = [](int value) {
      const int ansiIndex = kAnsiIndexByCmd[value & 0x0F];
      if ((value & 0x08) == 0) {
        return 30 + ansiIndex;
      }
      return 90 + ansiIndex;
    };

    auto bgCode = [](int value) {
      const int ansiIndex = kAnsiIndexByCmd[value & 0x0F];
      if ((value & 0x08) == 0) {
        return 40 + ansiIndex;
      }
      return 100 + ansiIndex;
    };

    return "\x1B[" + std::to_string(bgCode(background_)) + ";" + std::to_string(fgCode(foreground_)) + "m";
  }

  FileSystem& Shell::fileSystem() {
    return fs_;
  }

  const FileSystem& Shell::fileSystem() const {
    return fs_;
  }

  std::vector<std::string> Shell::commandNames() const {
    std::vector<std::string> names;
    names.reserve(commands_.size());
    for (const auto& item : commands_) {
      names.push_back(item.first);
    }
    std::sort(names.begin(), names.end());
    return names;
  }

  std::string Shell::trim(const std::string& value) {
    std::size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
      ++start;
    }

    std::size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
      --end;
    }
    return value.substr(start, end - start);
  }

  std::string Shell::toLowerAscii(std::string value) {
    for (char& ch : value) {
      ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return value;
  }

  std::string Shell::toUpperAscii(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
      return static_cast<char>(std::toupper(ch));
    });
    return value;
  }

  std::vector<std::string> Shell::splitCommand(const std::string& line) {
    std::vector<std::string> out;
    std::string token;
    bool inQuotes = false;

    for (char ch : line) {
      if (ch == '"') {
        inQuotes = !inQuotes;
        continue;
      }

      if (!inQuotes && std::isspace(static_cast<unsigned char>(ch))) {
        if (!token.empty()) {
          out.push_back(token);
          token.clear();
        }
        continue;
      }

      token.push_back(ch);
    }

    if (!token.empty()) {
      out.push_back(token);
    }

    return out;
  }

  std::string Shell::normalizeAssocExtension(const std::string& extension) {
    if (extension.empty()) {
      return extension;
    }
    std::string out = extension;
    if (out.front() != '.') {
      out.insert(out.begin(), '.');
    }
    for (std::size_t i = 1; i < out.size(); ++i) {
      out[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(out[i])));
    }
    return out;
  }

  void Shell::seedAssocRegistry() {
    const std::pair<const char*, const char*> seed[] = {
      {".001", "Bandizip.001"},
      {".386", "vxdfile"},
      {".3fr", "Honeyview.3fr"},
      {".3g2", "WMP11.AssocFile.3G2"},
      {".3gp", "WMP11.AssocFile.3GP"},
      {".7z", "Bandizip.7z"},
      {".AAC", "PotPlayer64.aac"},
      {".ac3", "PotPlayer64.ac3"},
      {".accdb", "Access.Application.16"},
      {".ace", "Bandizip.ace"},
      {".aif", "PotPlayer64.aif"},
      {".aiff", "PotPlayer64.aiff"},
      {".alz", "Bandizip.alz"},
      {".ape", "PotPlayer64.ape"},
      {".apng", "Honeyview.apng"},
      {".asf", "WMP11.AssocFile.ASF"},
      {".avi", "WMP11.AssocFile.AVI"},
      {".bat", "batfile"},
      {".bmp", "Honeyview.bmp"},
      {".bz2", "Bandizip.bz2"},
      {".cab", "Bandizip.cab"},
      {".cbz", "Honeyview.cbz"},
      {".cmd", "cmdfile"},
      {".com", "comfile"},
      {".css", "CSSfile"},
      {".csv", "Excel.CSV"},
      {".dll", "dllfile"},
      {".doc", "Word.Document.8"},
      {".docx", "Word.Document.12"},
      {".dts", "PotPlayer64.dts"},
      {".eac3", "PotPlayer64.eac3"},
      {".eml", "Outlook.File.eml.15"},
      {".exe", "exefile"},
      {".flac", "PotPlayer64.flac"},
      {".flv", "PotPlayer64.flv"},
      {".gif", "Honeyview.gif"},
      {".gz", "Bandizip.gz"},
      {".htm", "htmlfile"},
      {".html", "htmlfile"},
      {".ico", "icofile"},
      {".img", "Windows.IsoFile"},
      {".iso", "Windows.IsoFile"},
      {".jpeg", "Honeyview.jpeg"},
      {".jpg", "Honeyview.jpg"},
      {".js", "JSFile"},
      {".m4a", "PotPlayer64.m4a"},
      {".m4v", "WMP11.AssocFile.MP4"},
      {".mid", "WMP11.AssocFile.MIDI"},
      {".midi", "WMP11.AssocFile.MIDI"},
      {".mkv", "WMP11.AssocFile.MKV"},
      {".mov", "WMP11.AssocFile.MOV"},
      {".mp3", "PotPlayer64.mp3"},
      {".mp4", "WMP11.AssocFile.MP4"},
      {".mpeg", "PotPlayer64.mpeg"},
      {".mpg", "PotPlayer64.mpg"},
      {".ogg", "PotPlayer64.ogg"},
      {".opus", "PotPlayer64.opus"},
      {".pdf", "PdfGear.App.1"},
      {".png", "Honeyview.png"},
      {".ppt", "PowerPoint.Show.8"},
      {".pptx", "PowerPoint.Show.12"},
      {".rar", "Bandizip.rar"},
      {".reg", "regfile"},
      {".rtf", "Word.RTF.8"},
      {".srt", "PotPlayer64.srt"},
      {".svg", "svgfile"},
      {".tar", "Bandizip.tar"},
      {".tif", "Honeyview.tif"},
      {".tiff", "Honeyview.tiff"},
      {".txt", "txtfilelegacy"},
      {".url", "InternetShortcut"},
      {".vbs", "VBSFile"},
      {".wav", "PotPlayer64.wav"},
      {".webm", "PotPlayer64.webm"},
      {".webp", "Honeyview.webp"},
      {".wma", "PotPlayer64.wma"},
      {".wmv", "WMP11.AssocFile.WMV"},
      {".xls", "Excel.Sheet.8"},
      {".xlsx", "Excel.Sheet.12"},
      {".xml", "xmlfile"},
      {".xsl", "xslfile"},
      {".xz", "Bandizip.xz"},
      {".zip", "Bandizip.zip"},
      {".zipx", "Bandizip.zipx"},
      {".zst", "Bandizip.zst"}
    };

    for (const auto& kv : seed) {
      assocSet(kv.first, kv.second);
    }
  }

  void Shell::seedAttribEntries() {
    attribEntries_ = {
      {"A", "C:\\Users\\ShapeLayer\\.asc"},
      {"A", "C:\\Users\\ShapeLayer\\.bashrc"},
      {"A", "C:\\Users\\ShapeLayer\\.bash_history"},
      {"A", "C:\\Users\\ShapeLayer\\.bash_profile"},
      {"A", "C:\\Users\\ShapeLayer\\.gitconfig"},
      {"A", "C:\\Users\\ShapeLayer\\.zshrc"},
      {"A", "C:\\Users\\ShapeLayer\\delete"},
      {"A", "C:\\Users\\ShapeLayer\\electrum-private-keys-shapelayer.csv"},
      {"A", "C:\\Users\\ShapeLayer\\javalist"},
      {"A", "C:\\Users\\ShapeLayer\\kfxoutput.k4i"},
      {"A   H   I", "C:\\Users\\ShapeLayer\\NTUSER.DAT"},
      {"A  SH", "C:\\Users\\ShapeLayer\\ntuser.dat.LOG1"},
      {"A  SH", "C:\\Users\\ShapeLayer\\ntuser.dat.LOG2"},
      {"A  SH", "C:\\Users\\ShapeLayer\\NTUSER.DAT{7672b57b-978d-11ef-90c8-60f677f81799}.TM.blf"},
      {"A  SH", "C:\\Users\\ShapeLayer\\NTUSER.DAT{7672b57b-978d-11ef-90c8-60f677f81799}.TMContainer00000000000000000001.regtrans-ms"},
      {"A  SH", "C:\\Users\\ShapeLayer\\NTUSER.DAT{7672b57b-978d-11ef-90c8-60f677f81799}.TMContainer00000000000000000002.regtrans-ms"},
      {"SH", "C:\\Users\\ShapeLayer\\ntuser.ini"},
      {"A", "C:\\Users\\ShapeLayer\\Sti_Trace.log"}
    };
  }

  void Shell::registerBuiltins() {
    auto registerGeneric = [this](const std::string& n, const std::string& d) {
      const std::string lower = Shell::toLowerAscii(n);
      const std::string upper = toUpperAscii(n);
      registerCommand(std::make_unique<StaticCommand>(
        lower, d, [upper, d](Shell& shell, const std::vector<std::string>& args) {
          (void)shell;
          return genericHandler(upper, d, args);
        }));
    };

    registerCommand(std::make_unique<StaticCommand>(
      "assoc", "Displays or modifies file extension associations.",
      [](Shell& shell, const std::vector<std::string>& args) -> std::string {
        if (!args.empty() && args[0] == "/?") {
          return std::string(
            "Displays or modifies file extension associations\n\n"
            "ASSOC [.ext[=[fileType]]]\n\n"
            "  .ext      Specifies the file extension to associate the file type with\n"
            "  fileType  Specifies the file type to associate with the file extension\n\n"
            "Type ASSOC without parameters to display the current file associations.\n"
            "If ASSOC is invoked with just a file extension, it displays the current\n"
            "file association for that file extension.  Specify nothing for the file\n"
            "type and the command will delete the association for the file extension."
          );
        }

        if (args.empty()) {
          const std::vector<std::string> rows = shell.assocEntries();
          std::ostringstream oss;
          for (const auto& row : rows) {
            oss << row << "\n";
          }
          std::string out = oss.str();
          if (!out.empty()) {
            out.pop_back();
          }
          return out;
        }

        const std::string spec = args[0];
        const auto eq = spec.find('=');
        if (eq == std::string::npos) {
          std::string value;
          if (!shell.assocLookup(spec, value)) {
            return "File association not found for extension " + spec;
          }
          return Shell::normalizeAssocExtension(spec) + "=" + value;
        }

        const std::string ext = spec.substr(0, eq);
        const std::string fileType = spec.substr(eq + 1);
        if (fileType.empty()) {
          shell.assocRemove(ext);
          return std::string();
        }
        shell.assocSet(ext, fileType);
        std::string value;
        shell.assocLookup(ext, value);
        return Shell::normalizeAssocExtension(ext) + "=" + value;
      }
    ));

    registerCommand(std::make_unique<StaticCommand>(
      "attrib", "Displays or changes file attributes.",
      [](Shell& shell, const std::vector<std::string>& args) -> std::string {
        if (!args.empty() && args[0] == "/?") {
          return std::string(
            "ATTRIB [+R | -R] [+A | -A] [+S | -S] [+H | -H] [+O | -O] [+I | -I] [+X | -X] [+P | -P] [+U | -U]\n"
            "       [drive:][path][filename] [/S [/D]] [/L]\n\n"
            "  +   Sets an attribute.\n"
            "  -   Clears an attribute.\n"
            "  R   Read-only file attribute.\n"
            "  A   Archive file attribute.\n"
            "  S   System file attribute.\n"
            "  H   Hidden file attribute.\n"
            "  O   Offline attribute.\n"
            "  I   Not content indexed file attribute.\n"
            "  X   No scrub file attribute.\n"
            "  V   Integrity attribute.\n"
            "  P   Pinned attribute.\n"
            "  U   Unpinned attribute.\n"
            "  B   SMR Blob attribute.\n"
            "  [drive:][path][filename]\n"
            "      Specifies a file or files for attrib to process.\n"
            "  /S  Processes matching files in the current folder and all subfolders.\n"
            "  /D  Processes folders as well.\n"
            "  /L  Work on the attributes of the Symbolic Link versus the target."
          );
        }

        if (!args.empty()) {
          return std::string("Displays or changes file attributes.");
        }

        std::ostringstream oss;
        for (const auto& row : shell.attribEntries()) {
          oss << row.attributes;
          if (row.attributes.size() < 20) {
            oss << std::string(20 - row.attributes.size(), ' ');
          }
          oss << row.path << "\n";
        }
        std::string out = oss.str();
        if (!out.empty()) {
          out.pop_back();
        }
        return out;
      }
    ));

    registerCommand(std::make_unique<StaticCommand>(
      "break", "Sets or clears extended CTRL+C checking.",
      [](Shell& shell, const std::vector<std::string>& args) -> std::string {
        (void)shell;
        if (!args.empty() && args[0] == "/?") {
          return std::string(
            "Sets or Clears Extended CTRL+C checking on DOS system\n\n"
            "This is present for Compatibility with DOS systems. It has no effect\n"
            "under Windows.\n\n"
            "If Command Extensions are enabled, and running on the Windows\n"
            "platform, then the BREAK command will enter a hard coded breakpoint\n"
            "if being debugged by a debugger."
          );
        }
        return std::string();
      }
    ));

    registerCommand(std::make_unique<StaticCommand>(
      "bcdedit", "Sets properties in boot database to control boot loading.",
      [](Shell& shell, const std::vector<std::string>& args) -> std::string {
        (void)shell;
        if (!args.empty() && args[0] == "/?") {
          return std::string(
            "BCDEDIT - Boot Configuration Data Store Editor\n\n"
            "The Bcdedit.exe command-line tool modifies the boot configuration data store.\n"
            "The boot configuration data store contains boot configuration parameters and\n"
            "controls how the operating system is booted. These parameters were previously\n"
            "in the Boot.ini file (in BIOS-based operating systems) or in the nonvolatile\n"
            "RAM entries (in Extensible Firmware Interface-based operating systems). You can\n"
            "use Bcdedit.exe to add, delete, edit, and append entries in the boot\n"
            "configuration data store.\n\n"
            "For detailed command and option information, type bcdedit.exe /? <command>. For\n"
            "example, to display detailed information about the /createstore command, type:\n\n"
            "     bcdedit.exe /? /createstore\n\n"
            "For an alphabetical list of topics in this help file, run \"bcdedit /? TOPICS\".\n\n"
            "Commands that operate on a store\n"
            "================================\n"
            "/store          Used to specify a BCD store other than the current system default.\n"
            "/createstore    Creates a new and empty boot configuration data store.\n"
            "/export         Exports the contents of the system store to a file. This file\n"
            "                can be used later to restore the state of the system store.\n"
            "/import         Restores the state of the system store using a backup file\n"
            "                created with the /export command.\n"
            "/sysstore       Sets the system store device (only affects EFI systems, does\n"
            "                not persist across reboots, and is only used in cases where\n"
            "                the system store device is ambiguous).\n\n"
            "Commands that operate on entries in a store\n"
            "===========================================\n"
            "/copy           Makes copies of entries in the store.\n"
            "/create         Creates new entries in the store.\n"
            "/delete         Deletes entries from the store.\n"
            "/mirror         Creates mirror of entries in the store.\n\n"
            "Run bcdedit /? ID for information about identifiers used by these commands.\n\n"
            "Commands that operate on entry options\n"
            "======================================\n"
            "/deletevalue    Deletes entry options from the store.\n"
            "/set            Sets entry option values in the store.\n\n"
            "Run bcdedit /? TYPES for a list of datatypes used by these commands.\n"
            "Run bcdedit /? FORMATS for a list of valid data formats.\n\n"
            "Commands that control output\n"
            "============================\n"
            "/enum           Lists entries in the store.\n"
            "/v              Command-line option that displays entry identifiers in full,\n"
            "                rather than using names for well-known identifiers.\n"
            "                Use /v by itself as a command to display entry identifiers\n"
            "                in full for the ACTIVE type.\n\n"
            "Running \"bcdedit\" by itself is equivalent to running \"bcdedit /enum ACTIVE\".\n\n"
            "Commands that control the boot manager\n"
            "======================================\n"
            "/bootsequence   Sets the one-time boot sequence for the boot manager.\n"
            "/default        Sets the default entry that the boot manager will use.\n"
            "/displayorder   Sets the order in which the boot manager displays the\n"
            "                multiboot menu.\n"
            "/timeout        Sets the boot manager time-out value.\n"
            "/toolsdisplayorder  Sets the order in which the boot manager displays\n"
            "                    the tools menu.\n\n"
            "Commands that control Emergency Management Services for a boot application\n"
            "==========================================================================\n"
            "/bootems        Enables or disables Emergency Management Services\n"
            "                for a boot application.\n"
            "/ems            Enables or disables Emergency Management Services for an\n"
            "                operating system entry.\n"
            "/emssettings    Sets the global Emergency Management Services parameters.\n\n"
            "Command that control debugging\n"
            "==============================\n"
            "/bootdebug      Enables or disables boot debugging for a boot application.\n"
            "/dbgsettings    Sets the global debugger parameters.\n"
            "/debug          Enables or disables kernel debugging for an operating system\n"
            "                entry.\n"
            "/hypervisorsettings  Sets the hypervisor parameters.\n\n"
            "Command that control remote event logging\n"
            "=========================================\n"
            "/eventsettings  Sets the global remote event logging parameters.\n"
            "/event          Enables or disables remote event logging for an operating\n"
            "                system entry."
          );
        }

        return std::string("The boot configuration data store could not be opened.\n"
                            "Access is denied.");
      }
    ));

    registerCommand(std::make_unique<StaticCommand>(
      "cacls", "Displays or modifies access control lists (ACLs) of files.",
      [](Shell& shell, const std::vector<std::string>& args) -> std::string {
        (void)shell;
        if (!args.empty() && args[0] != "/?") {
          return std::string("NOTE: Cacls is now deprecated, please use Icacls.\n\n"
                             "The command is processed in compatibility mode in this emulator.");
        }

        return std::string(
          "NOTE: Cacls is now deprecated, please use Icacls.\n\n"
          "Displays or modifies access control lists (ACLs) of files\n\n"
          "CACLS filename [/T] [/M] [/L] [/S[:SDDL]] [/E] [/C] [/G user:perm]\n"
          "       [/R user [...]] [/P user:perm [...]] [/D user [...]]\n"
          "   filename      Displays ACLs.\n"
          "   /T            Changes ACLs of specified files in\n"
          "                 the current directory and all subdirectories.\n"
          "   /L            Work on the Symbolic Link itself versus the target\n"
          "   /M            Changes ACLs of volumes mounted to a directory\n"
          "   /S            Displays the SDDL string for the DACL.\n"
          "   /S:SDDL       Replaces the ACLs with those specified in the SDDL string\n"
          "                 (not valid with /E, /G, /R, /P, or /D).\n"
          "   /E            Edit ACL instead of replacing it.\n"
          "   /C            Continue on access denied errors.\n"
          "   /G user:perm  Grant specified user access rights.\n"
          "                 Perm can be: R  Read\n"
          "                              W  Write\n"
          "                              C  Change (write)\n"
          "                              F  Full control\n"
          "   /R user       Revoke specified user's access rights (only valid with /E).\n"
          "   /P user:perm  Replace specified user's access rights.\n"
          "                 Perm can be: N  None\n"
          "                              R  Read\n"
          "                              W  Write\n"
          "                              C  Change (write)\n"
          "                              F  Full control\n"
          "   /D user       Deny specified user access.\n"
          "Wildcards can be used to specify more than one file in a command.\n"
          "You can specify more than one user in a command.\n\n"
          "Abbreviations:\n"
          "   CI - Container Inherit.\n"
          "        The ACE will be inherited by directories.\n"
          "   OI - Object Inherit.\n"
          "        The ACE will be inherited by files.\n"
          "   IO - Inherit Only.\n"
          "        The ACE does not apply to the current file/directory.\n"
          "   ID - Inherited.\n"
          "        The ACE was inherited from the parent directory's ACL."
        );
      }
    ));

    registerCommand(std::make_unique<StaticCommand>(
      "call", "Calls one batch program from another.",
      [](Shell& shell, const std::vector<std::string>& args) -> std::string {
        (void)shell;
        if (!args.empty() && args[0] == "/?") {
          return std::string(
            "Calls one batch program from another.\n\n"
            "CALL [drive:][path]filename [batch-parameters]\n\n"
            "  batch-parameters   Specifies any command-line information required by the\n"
            "                     batch program.\n\n"
            "If Command Extensions are enabled CALL changes as follows:\n\n"
            "CALL command now accepts labels as the target of the CALL.  The syntax\n"
            "is:\n\n"
            "    CALL :label arguments\n\n"
            "A new batch file context is created with the specified arguments and\n"
            "control is passed to the statement after the label specified.  You must\n"
            "\"exit\" twice by reaching the end of the batch script file twice.  The\n"
            "first time you read the end, control will return to just after the CALL\n"
            "statement.  The second time will exit the batch script.  Type GOTO /?\n"
            "for a description of the GOTO :EOF extension that will allow you to\n"
            "\"return\" from a batch script.\n\n"
            "In addition, expansion of batch script argument references (%0, %1,\n"
            "etc.) have been changed as follows:\n\n"
            "    %* in a batch script refers to all the arguments (e.g. %1 %2 %3\n"
            "        %4 %5 ...)\n\n"
            "    Substitution of batch parameters (%n) has been enhanced.  You can\n"
            "    now use the following optional syntax:\n\n"
            "        %~1         - expands %1 removing any surrounding quotes (\")\n"
            "        %~f1        - expands %1 to a fully qualified path name\n"
            "        %~d1        - expands %1 to a drive letter only\n"
            "        %~p1        - expands %1 to a path only\n"
            "        %~n1        - expands %1 to a file name only\n"
            "        %~x1        - expands %1 to a file extension only\n"
            "        %~s1        - expanded path contains short names only\n"
            "        %~a1        - expands %1 to file attributes\n"
            "        %~t1        - expands %1 to date/time of file\n"
            "        %~z1        - expands %1 to size of file\n"
            "        %~$PATH:1   - searches the directories listed in the PATH\n"
            "                       environment variable and expands %1 to the fully\n"
            "                       qualified name of the first one found."
          );
        }

        return std::string("The syntax of the command is incorrect.");
      }
    ));

    registerCommand(std::make_unique<StaticCommand>(
      "chcp", "Displays or sets the active code page number.",
      [](Shell& shell, const std::vector<std::string>& args) -> std::string {
        static const std::set<int> kSupported = {437, 65001, 949};

        if (!args.empty() && args[0] == "/?") {
          return std::string(
            "Displays or sets the active code page number.\n\n"
            "CHCP [nnn]\n\n"
            "  nnn   Specifies a code page number."
          );
        }

        if (args.empty()) {
          return "Active code page: " + std::to_string(shell.activeCodePage());
        }

        if (args.size() > 1) {
          return "Invalid parameter - " + args[1];
        }

        const std::string& raw = args[0];
        if (raw.empty() || !std::all_of(raw.begin(), raw.end(), [](unsigned char ch) { return std::isdigit(ch) != 0; })) {
          return "Invalid code page";
        }

        const int cp = std::stoi(raw);
        if (kSupported.find(cp) == kSupported.end()) {
          return "Invalid code page";
        }

        shell.setActiveCodePage(cp);
        return "Active code page: " + std::to_string(cp);
      }
    ));

    registerGeneric("chkdsk", "Checks a disk and displays a status report.");
    registerGeneric("chkntfs", "Displays or modifies the checking of disk at boot time.");
    registerGeneric("comp", "Compares the contents of two files or sets of files.");
    registerGeneric("compact", "Displays or alters the compression of files on NTFS partitions.");
    registerGeneric("convert", "Converts FAT volumes to NTFS.");
    registerGeneric("copy", "Copies one or more files to another location.");
    registerGeneric("del", "Deletes one or more files.");
    registerGeneric("diskpart", "Displays or configures Disk Partition properties.");
    registerGeneric("doskey", "Edits command lines, recalls commands, and creates macros.");
    registerGeneric("driverquery", "Displays current device driver status and properties.");
    registerGeneric("endlocal", "Ends localization of environment changes in a batch file.");
    registerGeneric("erase", "Deletes one or more files.");
    registerGeneric("fc", "Compares files and displays differences between them.");
    registerGeneric("find", "Searches for a text string in files.");
    registerGeneric("findstr", "Searches for strings in files.");
    registerGeneric("for", "Runs a specified command for each file in a set.");
    registerGeneric("format", "Formats a disk for use with Windows.");
    registerGeneric("fsutil", "Displays or configures file system properties.");
    registerGeneric("ftype", "Displays or modifies file types used in associations.");
    registerGeneric("goto", "Directs the command interpreter to a labeled line.");
    registerGeneric("gpresult", "Displays Group Policy information for machine or user.");
    registerGeneric("icacls", "Display, modify, backup, or restore ACLs.");
    registerGeneric("if", "Performs conditional processing in batch programs.");
    registerGeneric("label", "Creates, changes, or deletes the volume label of a disk.");
    registerGeneric("mklink", "Creates Symbolic Links and Hard Links.");
    registerGeneric("mode", "Configures a system device.");
    registerGeneric("more", "Displays output one screen at a time.");
    registerGeneric("move", "Moves files from one directory to another.");
    registerGeneric("openfiles", "Displays files opened by remote users for a share.");
    registerGeneric("path", "Displays or sets a search path for executable files.");
    registerGeneric("popd", "Restores the previous value of current directory saved by PUSHD.");
    registerGeneric("print", "Prints a text file.");
    registerGeneric("prompt", "Changes the Windows command prompt.");
    registerGeneric("pushd", "Saves the current directory then changes it.");
    registerGeneric("rd", "Removes a directory.");
    registerGeneric("recover", "Recovers readable information from a bad disk.");
    registerGeneric("ren", "Renames a file or files.");
    registerGeneric("rename", "Renames a file or files.");
    registerGeneric("replace", "Replaces files.");
    registerGeneric("rmdir", "Removes a directory.");
    registerGeneric("robocopy", "Advanced utility to copy files and directory trees.");
    registerGeneric("set", "Displays, sets, or removes environment variables.");
    registerGeneric("setlocal", "Begins localization of environment changes in a batch file.");
    registerGeneric("sc", "Displays or configures services.");
    registerGeneric("schtasks", "Schedules commands and programs to run.");
    registerGeneric("shift", "Shifts the position of replaceable parameters.");
    registerGeneric("shutdown", "Allows proper local or remote machine shutdown.");
    registerGeneric("sort", "Sorts input.");
    registerGeneric("start", "Starts a separate window to run a command.");
    registerGeneric("subst", "Associates a path with a drive letter.");
    registerGeneric("systeminfo", "Displays machine specific properties and configuration.");
    registerGeneric("tasklist", "Displays currently running tasks including services.");
    registerGeneric("taskkill", "Stops a running process or application.");
    registerGeneric("title", "Sets the window title for a CMD.EXE session.");
    registerGeneric("tree", "Graphically displays the directory structure of a drive or path.");
    registerGeneric("type", "Displays the contents of a text file.");
    registerGeneric("verify", "Tells whether to verify that files are written correctly.");
    registerGeneric("vol", "Displays a disk volume label and serial number.");
    registerGeneric("xcopy", "Copies files and directory trees.");
    registerGeneric("wmic", "Displays WMI information inside interactive command shell.");

    registerCommand(std::make_unique<StaticCommand>(
      "echo", "Displays messages, or turns command echoing on or off.",
      [](Shell& shell, const std::vector<std::string>& args) {
        (void)shell;
        if (!args.empty() && args[0] == "/?") {
          return std::string("ECHO\n    Displays messages, or turns command echoing on or off.");
        }
        if (args.empty()) {
          return std::string("ECHO is on.");
        }
        return joinArgs(args);
      }
    ));

    registerCommand(std::make_unique<StaticCommand>(
      "pause", "Suspends processing and displays a message.",
      [](Shell& shell, const std::vector<std::string>& args) {
        (void)shell;
        if (!args.empty() && args[0] == "/?") {
          return std::string("PAUSE\n    Suspends processing and displays a message.");
        }
        return std::string("Press any key to continue . . .");
      }
    ));

    registerCommand(std::make_unique<StaticCommand>(
      "rem", "Records comments in batch files.",
      [](Shell& shell, const std::vector<std::string>& args) {
        (void)shell;
        (void)args;
        return std::string();
      }
    ));

    registerCommand(std::make_unique<DateCommand>());

    registerCommand(std::make_unique<StaticCommand>(
      "time", "Displays or sets the system time.",
      [](Shell& shell, const std::vector<std::string>& args) {
        if (!args.empty() && args[0] == "/?") {
          return std::string("TIME\n    Displays or sets the system time.");
        }
        return std::string("The current time is: ") + shell.clock().timeString();
      }
    ));

    registerCommand(std::make_unique<StaticCommand>(
      "ver", "Displays the Windows version.",
      [](Shell& shell, const std::vector<std::string>& args) {
        (void)shell;
        if (!args.empty() && args[0] == "/?") {
          return std::string("VER\n    Displays the Windows version.");
        }
        return std::string("Microsoft Windows [Version 10.0]");
      }
    ));

    registerCommand(std::make_unique<CdCommand>());
    registerCommand(std::make_unique<ChdirCommand>());
    registerCommand(std::make_unique<ClsCommand>());
    registerCommand(std::make_unique<CmdCommand>());
    registerCommand(std::make_unique<ColorCommand>());
    registerCommand(std::make_unique<ExitCommand>());
    registerCommand(std::make_unique<MdCommand>());
    registerCommand(std::make_unique<MkdirCommand>());
    registerCommand(std::make_unique<DirCommand>());
    registerCommand(std::make_unique<PwdCommand>());
    registerCommand(std::make_unique<HelpCommand>());
  }

  void Shell::registerCommand(std::unique_ptr<Command> command) {
    const std::string commandName = command->name();
    if (commands_.find(commandName) == commands_.end()) {
      commands_[commandName] = std::move(command);
    }
  }

}  // namespace cmd
