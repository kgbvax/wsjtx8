#ifndef NETWORK_SENT_DECODES_HPP__
#define NETWORK_SENT_DECODES_HPP__

#include <QString>
#include <QStringList>

// The recent decode lines that WSJT-X sent to the UDP clients as Decode
// messages, newest last.
//
// A Reply from a client must describe a prior decode. Stock WSJT-X looks
// for the decode only in the Band Activity window. A display filter, for
// example "CQ only", keeps lines out of that window, so a Reply to such a
// line has no effect, although the client received the line as a Decode.
// MainWindow::replyToCQ looks in this list when the Band Activity window
// does not have the line.
class SentDecodes
{
public:
  // About 3 minutes of a busy FT8 band. A Reply to an older decode is of
  // no use for a QSO.
  static int const default_capacity {1000};

  explicit SentDecodes (int capacity = default_capacity)
    : capacity_ {capacity > 0 ? capacity : 1}
  {
  }

  // Keep one decode line, for example "075615  16  0.2 2578 ~  DC2W
  // UA1AQC KO59". The oldest line goes when the list is full.
  void add (QString const& line)
  {
    lines_ << line;
    while (lines_.size () > capacity_)
      {
        lines_.removeFirst ();
      }
  }

  // True if a kept line contains message_line, the same test as the
  // search in the Band Activity window.
  bool contains (QString const& message_line) const
  {
    if (!message_line.size ())
      {
        return false;
      }
    for (auto i = lines_.size () - 1; i >= 0; --i)
      {
        if (lines_.at (i).contains (message_line))
          {
            return true;
          }
      }
    return false;
  }

  int size () const {return lines_.size ();}

private:
  int capacity_;
  QStringList lines_;
};

#endif
