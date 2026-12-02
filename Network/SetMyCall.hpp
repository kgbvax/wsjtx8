#ifndef NETWORK_SET_MY_CALL_HPP__
#define NETWORK_SET_MY_CALL_HPP__

#include <QString>
#include <QRegularExpression>

#include "Radio.hpp"

// The callsign rule of the UDP extension message Set My Call, see
// Network/NetworkMessage.hpp.
namespace SetMyCall
{
  // The callsign to use for a requested Call: an empty string or the
  // configured callsign clears the temporary callsign. Returns false if
  // the request is not a callsign, then the callsign does not change.
  //
  // Any callsign is allowed, also one with another base callsign than
  // the configured one (for example DC2W at the station of DL9ET): the
  // program that sends the message decides which callsigns it uses. A
  // callsign has 1 to 3 parts of letters and digits separated by "/",
  // 3 to 15 characters in all, and a digit and a letter in it. The
  // compare does not regard case. A compound or otherwise nonstandard
  // callsign is hashed by the 77-bit messages, as when the operator
  // sets it in the Settings dialog.
  inline bool override_for (QString const& call, QString const& configured_callsign
                            , QString * override_call)
  {
    auto const requested = call.trimmed ().toUpper ();
    auto const configured = configured_callsign.trimmed ().toUpper ();
    if (!requested.size () || requested == configured)
      {
        override_call->clear ();
        return true;
      }
    QRegularExpression const callsign {"^[A-Z0-9]+(/[A-Z0-9]+){0,2}$"};
    if (requested.size () < 3 || requested.size () > 15
        || !callsign.match (requested).hasMatch ()
        || !requested.contains (QRegularExpression {"[0-9]"})
        || !requested.contains (QRegularExpression {"[A-Z]"}))
      {
        return false;
      }
    *override_call = requested;
    return true;
  }
}

#endif
