#ifndef COMMAND_PROCESSOR_H
#define COMMAND_PROCESSOR_H

#include <string>
#include <vector>
#include <map>
#include <functional>

/**
 * @class CommandProcessor
 * @brief Parses command directives from TaskInfo and generates executable shell scripts.
 *
 * Handles various command types like scripts, multiwfn, copy, move, analysis, etc.
 * Also performs placeholder substitution ([rootname], [taskname], etc.).
 */
class CommandProcessor {
public:
    /**
     * Constructor.
     * @param scriptsPath Path to the main $tasker_scripts directory.
     * @param wfnExamplesPath Path to the $wfn_examples directory (for Multiwfn templates).
     * @param externalScriptsPath Path to external scripts/binaries (added to PATH).
     */
    CommandProcessor(std::string scriptsPath, std::string wfnExamplesPath, std::string externalScriptsPath);

    /**
     * Parses a list of raw command strings (from TaskInfo) and writes executable
     * shell scripts ('pre_comd' and 'comd') to the output directory.
     *
     * @param preCommands List of raw pre-processing command strings.
     * @param postCommands List of raw post-processing command strings.
     * @param outputDir The directory where the script files ('pre_comd', 'comd') will be written.
     * @param taskName The name of the current task (for placeholder substitution).
     * @param rootName The name of the parent directory (for placeholder substitution).
     * @param originName The original base name of the input structure file (for placeholder substitution).
     * @param hasArchive Whether this task has archive information that needs to be processed.
     * @param archiveProperties The list of archive properties (e.g., soc, freq, tddft).
     * @param headerVariables YAML header variables from task file (for autorun support).
     */
    void parseAndWriteCommands(const std::vector<std::string>& preCommands,
                               const std::vector<std::string>& postCommands,
                               const std::string& outputDir,
                               const std::string& taskName,
                               const std::string& rootName,
                               const std::string& originName,
                               bool hasArchive = false,
                               const std::vector<std::string>& archiveProperties = {},
                               const std::map<std::string, std::string>& headerVariables = {});

    /**
     * @brief Static method to substitute placeholders in any text string.
     * This provides a unified way to handle placeholder substitution across the codebase.
     * @param text Text string with placeholders.
     * @param taskName Current task name.
     * @param rootName Parent directory name.
     * @param originName Original input base name.
     * @return Text string with placeholders replaced.
     */
    static std::string substitutePlaceholdersStatic(const std::string& text,
                                                   const std::string& taskName,
                                                   const std::string& rootName,
                                                   const std::string& originName);

private:
    // Type alias for command handler functions
    using CommandHandler = std::function<std::vector<std::string>(const std::string& content)>;
    // Dispatch table mapping command keywords to handler functions
    std::map<std::string, CommandHandler> commandDispatch_;

    // Paths needed for command generation
    std::string scriptsPath_;
    std::string wfnExamplesPath_;
    std::string externalScriptsPath_;

    /**
     * @brief Handles a single raw command string, substituting placeholders and dispatching to the correct parser.
     * @param command Raw command string (e.g., "scripts=(fchk|vib)", "cp(a,b)", "my_script.sh").
     * @param taskName Current task name.
     * @param rootName Parent directory name.
     * @param originName Original input base name.
     * @return Vector of generated shell command lines.
     */
    std::vector<std::string> handleCommand(const std::string& command,
                                           const std::string& taskName,
                                           const std::string& rootName,
                                           const std::string& originName);

    /**
     * @brief Substitutes placeholders like [taskname] in a command string.
     * @param command Command string with placeholders.
     * @param taskName Current task name.
     * @param rootName Parent directory name.
     * @param originName Original input base name.
     * @return Command string with placeholders replaced.
     */
    std::string substitutePlaceholders(const std::string& command,
                                      const std::string& taskName,
                                      const std::string& rootName,
                                      const std::string& originName);

    // --- Individual Command Parsers ---
    std::vector<std::string> parseScripts(const std::string& content);
    std::vector<std::string> parseMultiwfn(const std::string& content);
    std::vector<std::string> parseCopy(const std::string& content);
    std::vector<std::string> parseBanewfn(const std::string& content);
    std::vector<std::string> parseAnalysis(const std::string& content);
    std::vector<std::string> parseResult(const std::string& content);
    std::vector<std::string> parseBenv(const std::string& content);
    std::vector<std::string> defaultHandler(const std::string& command); // Handles plain commands

    /**
     * @brief Writes a list of processed commands to a specified script file.
     * Includes necessary environment variable setup.
     * @param commands Vector of shell command lines to write.
     * @param outputFilePath Path to the output script file (e.g., pre_comd, comd).
     * @param scriptType A comment indicating the script type (e.g., "Pre-command", "Post-command").
     * @param taskName Optional task name for environment variable setup (used in comd files).
     * @param rootName Optional root name for environment variable setup (used in comd files).
     * @param originName Optional origin name for environment variable setup (used in comd files).
     * @return True if writing was successful, false otherwise.
     */
     bool writeScriptFile(const std::vector<std::string>& commands,
                         const std::string& outputFilePath,
                         const std::string& scriptType,
                         const std::string& taskName = "",
                         const std::string& rootName = "",
                         const std::string& originName = "");
};

#endif // COMMAND_PROCESSOR_H 