#ifndef NETWORK_SET_MY_CALL_HPP__
#define NETWORK_SET_MY_CALL_HPP__

#include <QString>
#include <QRegularExpression>

#include "Radio.hpp"

// The callsign rule of the UDP extension message Set My Call, see
// Network/NetworkMessage.hpp.
namespace SetMyCall
{
  // The callsign to use for a requested Call: an empty string clears
  // the temporary callsign. Returns false if the request is not
  // allowed, then the callsign does not change.
  //
  // Allowed are an empty Call, the configured callsign, and the base
  // callsign of the configured callsign with a suffix of 1 to 4
  // letters or digits, for example /P, /A or /QRP. The compare does
  // not regard case. /P and /R are standard suffixes of the 77-bit
  // messages; other suffixes make a nonstandard callsign, which the
  // 77-bit messages hash, as when the operator sets such a callsign
  // in the Settings dialog.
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
    auto const base = Radio::base_callsign (configured);
    if (!base.size ())
      {
        return false;
      }
    QRegularExpression const with_suffix {
      "^" + QRegularExpression::escape (base) + "/[A-Z0-9]{1,4}$"};
    if (!with_suffix.match (requested).hasMatch ())
      {
        return false;
      }
    *override_call = requested;
    return true;
  }
}

#endif
