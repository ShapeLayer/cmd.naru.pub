#pragma once

#include <memory>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include "shell/command.hpp"
#include "system/emulated_clock.hpp"
#include "system/file_system.hpp"

namespace cmd {

  class Shell {
  public:
    struct AttribEntry {
      std::string attributes;
      std::string path;
    };

    Shell();

    static std::string bannerText();
    std::string execute(const std::string& input);
    std::string prompt() const;
    void setColors(int background, int foreground);
    void resetColors();
    int backgroundColor() const;
    int foregroundColor() const;
    int defaultBackgroundColor() const;
    int defaultForegroundColor() const;
    std::string ansiColorSequence() const;

    std::vector<std::string> assocEntries() const;
    bool assocLookup(const std::string& extension, std::string& value) const;
    void assocSet(const std::string& extension, const std::string& fileType);
    void assocRemove(const std::string& extension);

    const std::vector<AttribEntry>& attribEntries() const;
    int activeCodePage() const;
    void setActiveCodePage(int codePage);
    const EmulatedClock& clock() const;
    EmulatedClock& clock();
    void beginDateInputMode();
    bool isDateInputMode() const;

    FileSystem& fileSystem();
    const FileSystem& fileSystem() const;
    std::vector<std::string> commandNames() const;

  private:
    static std::string trim(const std::string& value);
    static std::string toLowerAscii(std::string value);
    static std::string toUpperAscii(std::string value);
    static std::vector<std::string> splitCommand(const std::string& line);
    static std::string normalizeAssocExtension(const std::string& extension);
    void registerBuiltins();
    void registerCommand(std::unique_ptr<Command> command);
    void seedAssocRegistry();
    void seedAttribEntries();

  private:
    FileSystem fs_;
    std::unordered_map<std::string, std::unique_ptr<Command>> commands_;
    int defaultBackground_;
    int defaultForeground_;
    int background_;
    int foreground_;
    int activeCodePage_;
    bool dateInputMode_;
    std::map<std::string, std::string> assocRegistry_;
    std::vector<AttribEntry> attribEntries_;
    EmulatedClock clock_;
  };

}  // namespace cmd
