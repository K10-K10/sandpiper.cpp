#ifndef SRC_SANDCLI_COMMAND_H_
#define SRC_SANDCLI_COMMAND_H_

#include <string_view>

namespace sandpiper::sand_cli {

int exec(std::string_view command);

int sand_logo();
int version();
int help();
int read_config();
int show_font_list();
}  // namespace sandpiper::sand_cli

#endif  // SRC_SANDCLI_COMMAND_H_
