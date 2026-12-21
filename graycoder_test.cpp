// Tests all classes and dialogs, used to measure the code coverage
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include <QApplication>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>

#include "graycodermaindialog.h"
#include "graycodermenudialog.h"
#include "qtgraycodermaindialog.h"
#include "qtgraycodermenudialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

void test_main_dialog()
{
  using ribi::GrayCoderMainDialog;
  check(GrayCoderMainDialog::BitStringToInt("101") == 5, "BitStringToInt");
  try
  {
    GrayCoderMainDialog::BitStringToInt("12");
    check(false, "BitStringToInt must throw on an invalid bit string");
  }
  catch (const std::logic_error&) {}

  GrayCoderMainDialog d(2);
  check(d.GetNormalInt() == 2, "GetNormalInt");
  check(d.GetNormalIntAsBitStr() == "10", "GetNormalIntAsBitStr");
  check(d.GetGrayInt() == 3, "GetGrayInt");
  check(d.GetGrayIntAsBitStr() == "11", "GetGrayIntAsBitStr");
  d.SetGrayInt(4);
  check(d.GetNormalInt() == 7, "SetGrayInt");
  d.SetNormalInt(7);
  check(d.GetGrayInt() == 4, "SetNormalInt");
  // A big number
  d.SetGrayInt(1 << 20);
  check(d.GetGrayInt() == (1 << 20), "SetGrayInt with a big number");

  std::stringstream s;
  s << d;
  check(s.str().find("Gray code value") != std::string::npos, "operator<<");
}

void test_menu_dialog()
{
  ribi::GrayCoderMenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"GrayCoder", arg} ) == 0, "Command-line argument " + arg);
  }
  check(d.Execute( {"GrayCoder"} ) == 0, "Without arguments, show the help");
  check(d.Execute( {"GrayCoder", "-d", "5"} ) == 0, "Decimal value");
  check(d.Execute( {"GrayCoder", "--dec", "five"} ) == 1, "Invalid decimal value");
  check(d.Execute( {"GrayCoder", "-b", "101"} ) == 0, "Binary value");
  check(d.Execute( {"GrayCoder", "--bin", "five"} ) == 1, "Invalid binary value");
  check(d.Execute( {"GrayCoder", "-x", "5"} ) == 1, "Unknown argument");
}

/// Close every modal dialog regularly, so that a modal dialog does not block the test
void close_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      if (QWidget * const w = QApplication::activeModalWidget()) { w->close(); }
    }
  );
  timer->start(100);
}

void press_key(QWidget& w, const Qt::Key key)
{
  QKeyEvent e(QEvent::KeyPress, key, Qt::NoModifier);
  QApplication::sendEvent(&w, &e);
}

void test_qt_main_dialog()
{
  ribi::QtGrayCoderMainDialog d;
  QSpinBox * const box_int = d.findChild<QSpinBox*>("box_int");
  QSpinBox * const box_gray = d.findChild<QSpinBox*>("box_gray");
  box_int->setValue(2);
  check(box_gray->value() == 3, "Setting the normal value sets the Gray code value");
  box_gray->setValue(4);
  check(box_int->value() == 7, "Setting the Gray code value sets the normal value");
  check(d.findChild<QLabel*>("value_gray_binary")->text() == "100", "Show the Gray code value in binary");
}

void test_qt_menu_dialog()
{
  ribi::QtGrayCoderMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_start")->click();
  press_key(d, Qt::Key_A);
  check(d.isVisible(), "Another key does not close the menu");
  press_key(d, Qt::Key_Escape);
  check(!d.isVisible(), "Escape closes the menu");
  d.show();
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_main_dialog();
  test_menu_dialog();

  QApplication app(argc, argv);
  close_modal_dialogs_regularly();
  test_qt_main_dialog();
  test_qt_menu_dialog();

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
