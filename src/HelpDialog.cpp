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
	<table border="1" cellpadding="5" cellspacing="0" width="100%">
	    <tr><th>Symbol</th><th>Value</th><th>Description</th></tr>
	    <tr><td><code>pi</code></td><td>3.14159265359</td><td>Archimedes' constant / Pi</td></tr>
	    <tr><td><code>e</code></td><td>2.71828182846</td><td>Euler's number (base of natural logarithms)</td></tr>
	    <tr><td><code>tau</code></td><td>6.28318530718</td><td>Circle constant (2 * pi)</td></tr>
	    <tr><td><code>phi</code></td><td>1.61803398875</td><td>Golden ratio</td></tr>
	    <tr><td><code>c</code></td><td>299,792,458</td><td>Speed of light in vacuum (m/s)</td></tr>
	    <tr><td><code>h</code></td><td>6.62607015e-34</td><td>Planck constant (J·s)</td></tr>
	    <tr><td><code>hbar</code></td><td>1.054571817e-34</td><td>Reduced Planck constant (J·s)</td></tr>
	    <tr><td><code>G</code></td><td>6.67430e-11</td><td>Newtonian constant of gravitation</td></tr>
	    <tr><td><code>g</code></td><td>9.80665</td><td>Standard acceleration due to gravity (m/s²)</td></tr>
	    <tr><td><code>kb</code></td><td>1.380649e-23</td><td>Boltzmann constant (J/K)</td></tr>
	    <tr><td><code>Na</code></td><td>6.02214076e23</td><td>Avogadro constant (1/mol)</td></tr>
	    <tr><td><code>R</code></td><td>8.314462618</td><td>Molar gas constant (J/(mol·K))</td></tr>
	    <tr><td><code>me</code></td><td>9.1093837e-31</td><td>Electron rest mass (kg)</td></tr>
	    <tr><td><code>mp</code></td><td>1.67262192e-27</td><td>Proton rest mass (kg)</td></tr>
	    <tr><td><code>eps0</code></td><td>8.854187817e-12</td><td>Vacuum permittivity (F/m)</td></tr>
	    <tr><td><code>mu0</code></td><td>1.25663706212e-6</td><td>Vacuum permeability (N/A²)</td></tr>
	</table>
)");

    layout->addWidget(browser);

    QPushButton *closeBtn = new QPushButton("Close", this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    layout->addWidget(closeBtn, 0, Qt::AlignRight);
}
