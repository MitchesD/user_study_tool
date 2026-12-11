#include <src/ParticipantDialog.h>

#include <QComboBox>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSpinBox>

ParticipantDialog::ParticipantDialog(QWidget *parent) : QDialog(parent), m_id(generateId())
{
    setWindowTitle(tr("New participant"));

    auto *idLabel = new QLabel(m_id, this);
    idLabel->setTextInteractionFlags(Qt::TextSelectableByMouse);

    // Item data is the value stored in the results file.
    m_gender = new QComboBox(this);
    m_gender->addItem(tr("Female"), QStringLiteral("female"));
    m_gender->addItem(tr("Male"), QStringLiteral("male"));
    m_gender->addItem(tr("Other"), QStringLiteral("other"));
    m_gender->addItem(tr("Prefer not to say"), QStringLiteral("not_stated"));
    m_gender->setPlaceholderText(tr("Select…"));
    m_gender->setCurrentIndex(-1);

    // 0 means "not entered yet"; it must be changed before OK is enabled.
    m_age = new QSpinBox(this);
    m_age->setRange(0, 120);
    m_age->setSpecialValueText(tr("–"));
    m_age->setValue(0);

    m_buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    m_buttons->button(QDialogButtonBox::Ok)->setText(tr("Start"));

    auto *form = new QFormLayout(this);
    form->addRow(tr("Participant ID:"), idLabel);
    form->addRow(tr("Gender:"), m_gender);
    form->addRow(tr("Age:"), m_age);
    form->addRow(m_buttons);

    connect(m_buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(m_buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(m_gender, &QComboBox::currentIndexChanged, this, &ParticipantDialog::updateOkButton);
    connect(m_age, &QSpinBox::valueChanged, this, &ParticipantDialog::updateOkButton);
    updateOkButton();
}

Participant ParticipantDialog::participant() const
{
    return {m_id, m_gender->currentData().toString(), m_age->value()};
}

QString ParticipantDialog::generateId()
{
    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss"));
    const quint32 suffix = QRandomGenerator::global()->bounded(0x10000u);
    return QStringLiteral("P%1-%2").arg(stamp).arg(suffix, 4, 16, QLatin1Char('0'));
}

void ParticipantDialog::updateOkButton()
{
    const bool complete = m_gender->currentIndex() >= 0 && m_age->value() > 0;
    m_buttons->button(QDialogButtonBox::Ok)->setEnabled(complete);
}
