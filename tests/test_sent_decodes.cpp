#include <QtTest>
#include <QString>

#include "Network/SentDecodes.hpp"

// Tests for the list of decodes sent to the UDP clients, see
// Network/SentDecodes.hpp.
class TestSentDecodes final
  : public QObject
{
  Q_OBJECT

private:
  // the line that MainWindow::replyToCQ builds from the fields of a Reply
  static QString reply_line (QString const& time, int snr, float delta_time
                             , unsigned delta_frequency, QString const& mode, QString const& text)
  {
    return QString {"%1 %2 %3 %4 %5 %6"}
      .arg (time)
      .arg (snr, 3)
      .arg (delta_time, 4, 'f', 1)
      .arg (delta_frequency, 4)
      .arg (mode, -2)
      .arg (text);
  }

private slots:
  void finds_a_caller_line ()
  {
    SentDecodes decodes;
    decodes.add ("075615  16  0.2 2578 ~  DC2W UA1AQC KO59");
    QVERIFY (decodes.contains (reply_line ("075615", 16, 0.2f, 2578, "~", "DC2W UA1AQC KO59")));
  }

  void finds_a_line_with_ap_information ()
  {
    // replyToCQ cuts the AP information and adds a space
    SentDecodes decodes;
    decodes.add ("075615 -12  0.3 1413 ~  DC2W BG1URZ ON80                     a2");
    QVERIFY (decodes.contains (reply_line ("075615", -12, 0.3f, 1413, "~", "DC2W BG1URZ ON80 ")));
  }

  void needs_every_field_to_match ()
  {
    SentDecodes decodes;
    decodes.add ("075615  16  0.2 2578 ~  DC2W UA1AQC KO59");
    QVERIFY (!decodes.contains (reply_line ("075630", 16, 0.2f, 2578, "~", "DC2W UA1AQC KO59")));
    QVERIFY (!decodes.contains (reply_line ("075615", 15, 0.2f, 2578, "~", "DC2W UA1AQC KO59")));
    QVERIFY (!decodes.contains (reply_line ("075615", 16, 0.3f, 2578, "~", "DC2W UA1AQC KO59")));
    QVERIFY (!decodes.contains (reply_line ("075615", 16, 0.2f, 2579, "~", "DC2W UA1AQC KO59")));
    QVERIFY (!decodes.contains (reply_line ("075615", 16, 0.2f, 2578, "~", "DC2W UT1US KN59")));
  }

  void finds_nothing_for_an_empty_line ()
  {
    SentDecodes decodes;
    decodes.add ("075615  16  0.2 2578 ~  DC2W UA1AQC KO59");
    QVERIFY (!decodes.contains (QString {}));
  }

  void drops_the_oldest_line_when_full ()
  {
    SentDecodes decodes {2};
    decodes.add ("075600   1  0.1 1000 ~  CQ OZ6NC JO55");
    decodes.add ("075615   2  0.1 1100 ~  CQ WA4BRX FM18");
    decodes.add ("075630   3  0.1 1200 ~  CQ HB9ACA JN36");
    QCOMPARE (decodes.size (), 2);
    QVERIFY (!decodes.contains ("075600   1  0.1 1000 ~  CQ OZ6NC JO55"));
    QVERIFY (decodes.contains ("075615   2  0.1 1100 ~  CQ WA4BRX FM18"));
    QVERIFY (decodes.contains ("075630   3  0.1 1200 ~  CQ HB9ACA JN36"));
  }
};

QTEST_GUILESS_MAIN (TestSentDecodes)

#include "test_sent_decodes.moc"
