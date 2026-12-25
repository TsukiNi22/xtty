/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 25/12/2026 by @author Tsukini

File Name:
##  @file reason.hpp

File Description:
##  What went wrong, in words to show
\**************************************************************/

#ifndef XTTY_REASON_H
    #define XTTY_REASON_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Exception
    #define _Attribute
    #include <utils/utils.hpp> // utils::exception::IException, _nodiscard
    #include <string_view>     // std::string_view
    #include <exception>       // std::exception
    #include <string>          // std::string

namespace xtty { // namespace start

//----------------------------------------------------------------//
/* FUNCTION */
// what() of libutils only names the kind of error, info() says what happened
_nodiscard inline std::string reason(const std::exception& error)
{
    const utils::exception::IException* detailed = dynamic_cast<const utils::exception::IException*>(&error);
    const std::string_view info = detailed != nullptr ? detailed->info() : "";

    if (info.empty() || info == "[None]") return error.what(); // "[None]": nothing added
    return std::string(error.what()) + ": " + std::string(info);
}

} // namespace end

#endif /* XTTY_REASON_H */
