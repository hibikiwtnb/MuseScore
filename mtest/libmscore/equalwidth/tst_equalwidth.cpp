//=============================================================================
//  MuseScore
//  Music Composition & Notation
//
//  This program is free software; you can redistribute it and/or modify
//  it under the terms of the GNU General Public License version 2
//  as published by the Free Software Foundation and appearing in
//  the file LICENCE.GPL
//=============================================================================

#include <QtTest/QtTest>
#include "mtest/testutils.h"
#include "libmscore/instrtemplate.h"
#include "libmscore/mscore.h"
#include "libmscore/score.h"
#include "libmscore/measure.h"
#include "libmscore/segment.h"
#include "libmscore/system.h"

#define DIR QString("libmscore/equalwidth/")

using namespace Ms;

//---------------------------------------------------------
//   TestEqualWidth
//    Four intended groups of four measures, including an opening
//    signature, a dense measure, and a measure with manual stretch.
//---------------------------------------------------------

class TestEqualWidth : public QObject, public MTest
      {
      Q_OBJECT

      MasterScore* load();

   private slots:
      void initTestCase()     { initMTest(); }
      void equalWidths();
      void overflow();
      void userStretch();
      void styleOff();
      void firstSystemIndentation();
      void videoView();
      void newScore();
      };

static QList<Measure*> systemMeasures(MasterScore* score, int idx)
      {
      QList<Measure*> ml;
      System* s = score->systems().at(idx);
      for (MeasureBase* mb : s->measures())
            if (mb->isMeasure())
                  ml.append(toMeasure(mb));
      return ml;
      }

// measures must not overlap and must stay inside the page width
static void checkNoOverflow(MasterScore* score, int idx)
      {
      QList<Measure*> ml = systemMeasures(score, idx);
      for (int i = 1; i < ml.size(); ++i)
            QVERIFY(ml[i - 1]->x() + ml[i - 1]->width() <= ml[i]->x() + 0.01);
      qreal pageWidth = score->styleD(Sid::pagePrintableWidth) * DPI;
      if (score->videoMode())
            pageWidth *= Score::VIDEO_PAGE_WIDTH_FACTOR;
      QVERIFY(ml.last()->x() + ml.last()->width() <= pageWidth + 0.01);
      }

MasterScore* TestEqualWidth::load()
      {
      MasterScore* score = readScore(DIR + "equalwidth.mscx");
      score->doLayout();
      return score;
      }

static void checkGrid(MasterScore* score, int expectedCount = 16)
      {
      Measure* first = score->firstMeasure();
      int measureCount = 0;
      for (int row = 0; row < score->systems().size(); ++row) {
            const QList<Measure*> measures = systemMeasures(score, row);
            if (measures.isEmpty())
                  continue;
            for (int col = 0; col < measures.size(); ++col) {
                  Measure* m = measures[col];
                  QVERIFY(qAbs(m->width() - first->width()) < 0.01);
                  QVERIFY(qAbs(m->x() - (first->x() + col * first->width())) < 0.01);
                  }
            measureCount += measures.size();
            checkNoOverflow(score, row);
            }
      QCOMPARE(measureCount, expectedCount);
      }

void TestEqualWidth::equalWidths()
      {
      MasterScore* score = load();
      QVERIFY(score->styleB(Sid::equalMeasureWidth));
      Measure* first = score->firstMeasure();
      QVERIFY(first->findSegmentR(SegmentType::KeySig, Fraction(0, 1)));
      QVERIFY(first->findSegmentR(SegmentType::TimeSig, Fraction(0, 1)));
      QVERIFY(first->first(SegmentType::ChordRest)->x() > first->firstEnabled()->x());
      checkGrid(score);
      delete score;
      }

void TestEqualWidth::overflow()
      {
      MasterScore* score = load();
      score->style().set(Sid::pagePrintableWidth, 0.75 * score->styleD(Sid::pagePrintableWidth));
      score->doLayout();
      QVERIFY(systemMeasures(score, 0).size() < 4);
      QVERIFY(score->systems().size() > 4);
      checkGrid(score);
      delete score;
      }

void TestEqualWidth::userStretch()
      {
      MasterScore* score = load();
      Measure* stretched = score->firstMeasure();
      while (stretched && stretched->userStretch() != 2.0)
            stretched = stretched->nextMeasure();
      QVERIFY(stretched);
      QVERIFY(qAbs(stretched->width() - score->firstMeasure()->width()) < 0.01);
      score->style().set(Sid::equalMeasureWidth, false);
      score->doLayout();
      QVERIFY(stretched->width() > stretched->nextMeasure()->width());
      delete score;
      }

void TestEqualWidth::styleOff()
      {
      MasterScore* score = load();
      score->style().set(Sid::equalMeasureWidth, false);
      score->doLayout();
      QList<Measure*> ml = systemMeasures(score, 0);
      QCOMPARE(ml.size(), 4);
      QVERIFY(ml[1]->width() > ml[2]->width() + 1.0);
      checkNoOverflow(score, 0);
      delete score;
      }

void TestEqualWidth::firstSystemIndentation()
      {
      MasterScore* score = load();
      QVERIFY(!score->styleB(Sid::enableIndentationOnFirstSystem));
      score->style().set(Sid::enableIndentationOnFirstSystem, true);
      score->doLayout();
      checkGrid(score);
      score->style().set(Sid::equalMeasureWidth, false);
      score->doLayout();
      QVERIFY(systemMeasures(score, 0).first()->x() > systemMeasures(score, 1).first()->x());
      delete score;
      }

void TestEqualWidth::videoView()
      {
      MasterScore* score = load();
      score->style().set(Sid::enableIndentationOnFirstSystem, true);
      score->setLayoutMode(LayoutMode::VIDEO);
      score->doLayout();
      checkGrid(score);
      delete score;
      }

void TestEqualWidth::newScore()
      {
      MasterScore score(MScore::defaultStyle());
      const InstrumentTemplate* piano = searchTemplate("piano");
      QVERIFY(piano);
      score.appendPart(piano);
      score.appendMeasures(64);
      score.doLayout();
      QVERIFY(!score.styleB(Sid::enableIndentationOnFirstSystem));
      QVERIFY(score.systems().size() > 1);
      checkGrid(&score, 64);
      }

QTEST_MAIN(TestEqualWidth)
#include "tst_equalwidth.moc"
