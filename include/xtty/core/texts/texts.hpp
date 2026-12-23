/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author Tsukini

File Name:
##  @file texts.hpp

File Description:
##  Texts of the interfaces, English and French
\**************************************************************/

#ifndef XTTY_TEXTS_H
    #define XTTY_TEXTS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>     // _nodiscard
    #include <x/design/Texts.hpp>  // x::design::Texts
    #include <string_view>         // std::string_view

namespace xtty::texts { // namespace start

//----------------------------------------------------------------//
/* PROTOTYPE */
// language: "en", "fr" or "auto" (the one of the system)
_nodiscard x::design::Texts make_texts(std::string_view language);

} // namespace end

#endif /* XTTY_TEXTS_H */
