#include "HelpDialog.h"
#include <QVBoxLayout>
#include <QTextBrowser>
#include <QPushButton>

HelpDialog::HelpDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Calculator Functions & Documentation");
    resize(600, 480);

    QVBoxLayout *layout = new QVBoxLayout(this);

    QTextBrowser *browser = new QTextBrowser(this);
    browser->setOpenExternalLinks(true);
    browser->setHtml(R"(
<h2>Qt Calculator Reference</h2>

<h3>Basic Expressions & Assignments</h3>
<ul>
    <li>Enter expressions line by line (one per line).</li>
    <li><b>Assign variables</b> using <code>=</code>: e.g., <code>x = 5 + 3</code> or <code>y = sqrt(x) * 2</code></li>
    <li>Variables defined in earlier lines can be used in subsequent expressions!</li>
    <li>Comments starting with <code>#</code> or <code>//</code> are ignored.</li>
</ul>

<h3>Operators</h3>
<table border="1" cellpadding="5" cellspacing="0" width="100%">
    <tr><th>Operator</th><th>Description</th><th>Example</th></tr>
    <tr><td><code>+</code>, <code>-</code></td><td>Addition, Subtraction, Unary minus</td><td><code>-5 + 10</code></td></tr>
    <tr><td><code>*</code>, <code>/</code>, <code>%</code></td><td>Multiplication, Division, Modulo</td><td><code>10 % 3</code></td></tr>
    <tr><td><code>^</code> or <code>**</code></td><td>Exponentiation (power)</td><td><code>2^8</code> or <code>2**8</code> (256)</td></tr>
    <tr><td><code>=</code></td><td>Variable Assignment</td><td><code>a = 42</code></td></tr>
</table>

<h3>Supported Functions</h3>
<table border="1" cellpadding="5" cellspacing="0" width="100%">
    <tr><th>Category</th><th>Functions</th><th>Example</th></tr>
    <tr><td>Square & Roots</td><td><code>sqrt(x)</code>, <code>cbrt(x)</code>, <code>pow(x, y)</code></td><td><code>sqrt(16)</code> &rarr; 4</td></tr>
    <tr><td>Trigonometry</td><td><code>sin(x)</code>, <code>cos(x)</code>, <code>tan(x)</code> (radians)</td><td><code>sin(pi / 2)</code> &rarr; 1</td></tr>
    <tr><td>Inverse Trig</td><td><code>asin(x)</code>, <code>acos(x)</code>, <code>atan(x)</code>, <code>atan2(y, x)</code></td><td><code>atan(1) * 4</code> &rarr; 3.14159...</td></tr>
    <tr><td>Hyperbolic</td><td><code>sinh(x)</code>, <code>cosh(x)</code>, <code>tanh(x)</code></td><td><code>cosh(0)</code> &rarr; 1</td></tr>
    <tr><td>Log & Exponential</td><td><code>exp(x)</code>, <code>log(x)</code>, <code>ln(x)</code>, <code>log10(x)</code>, <code>log2(x)</code></td><td><code>log10(100)</code> &rarr; 2</td></tr>
    <tr><td>Rounding & Abs</td><td><code>abs(x)</code>, <code>floor(x)</code>, <code>ceil(x)</code>, <code>round(x)</code>, <code>trunc(x)</code></td><td><code>floor(3.9)</code> &rarr; 3</td></tr>
    <tr><td>Min / Max / Angle</td><td><code>min(a, b)</code>, <code>max(a, b)</code>, <code>rad(deg)</code>, <code>deg(rad)</code></td><td><code>rad(180)</code> &rarr; pi</td></tr>
</table>

<h3>Constants</h3>
<ul>
    <li><code>pi</code> &approx; 3.14159265358979</li>
    <li><code>e</code> &approx; 2.71828182845904</li>
    <li><code>tau</code> &approx; 6.28318530717958</li>
    <li><code>phi</code> &approx; 1.61803398874989</li>
</ul>
)");

    layout->addWidget(browser);

    QPushButton *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignRight);
}
