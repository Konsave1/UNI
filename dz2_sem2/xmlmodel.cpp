#include "xmlmodel.h"

#include <QDomDocument>
#include <QFile>
#include <QFileInfo>
#include <QStringList>

namespace {

QStandardItem *addRow(QStandardItem *parent, const QString &label,
                      const QString &value)
{
    QStandardItem *item = new QStandardItem(label);
    QStandardItem *text = new QStandardItem(value.isEmpty() ? QStringLiteral("—") : value);
    parent->appendRow(QList<QStandardItem *>() << item << text);
    return item;
}

QString field(const QDomElement &element, const QString &name)
{
    return element.firstChildElement(name).text().trimmed();
}

QStringList leafValues(const QDomElement &element)
{
    QStringList values;
    if (element.isNull())
        return values;

    QDomElement child = element.firstChildElement();
    if (child.isNull()) {
        const QString value = element.text().trimmed();
        if (!value.isEmpty())
            values.append(value);
        return values;
    }

    while (!child.isNull()) {
        values.append(leafValues(child));
        child = child.nextSiblingElement();
    }
    return values;
}

}

XmlModel::XmlModel(QObject *parent) : QStandardItemModel(parent)
{
    setHorizontalHeaderLabels(QStringList() << "Поле" << "Значение");
}

XmlModel::XmlModel(const QString &fileName, QObject *parent) : XmlModel(parent)
{
    QFile file(fileName);
    if (!file.open(QIODevice::ReadOnly)) {
        errorMessage = QString("Не удалось открыть «%1».\n%2").arg(fileName, file.errorString());
        return;
    }

    QDomDocument document;
    QString errorText;
    int line = 0;
    int column = 0;
    if (!document.setContent(&file, &errorText, &line, &column)) {
        errorMessage = QString("Ошибка в «%1», строка %2, столбец %3.\n%4")
                           .arg(fileName).arg(line).arg(column).arg(errorText);
        return;
    }

    QStandardItem *fileItem = new QStandardItem(QFileInfo(fileName).fileName());
    fileItem->setToolTip(fileName);
    addOrganizations(document.documentElement(), fileItem);
    if (fileItem->rowCount() == 0) {
        delete fileItem;
        errorMessage = QString("В файле «%1» нет записей о заведениях.").arg(fileName);
        return;
    }
    appendRow(QList<QStandardItem *>() << fileItem << new QStandardItem);
}

QString XmlModel::error() const
{
    return errorMessage;
}

void XmlModel::addOrganizations(const QDomElement &element, QStandardItem *fileItem)
{
    if (!element.firstChildElement("Name").isNull()) {
        addOrganization(element, fileItem);
        return;
    }

    for (QDomElement child = element.firstChildElement(); !child.isNull();
         child = child.nextSiblingElement()) {
        addOrganizations(child, fileItem);
    }
}

void XmlModel::addOrganization(const QDomElement &element, QStandardItem *fileItem)
{
    QStandardItem *organization = addRow(fileItem, "Название организации",
                                          field(element, "Name"));
    addRow(organization, "Административный округ", field(element, "AdmArea"));
    addRow(organization, "Район", field(element, "District"));
    addRow(organization, "Адрес", field(element, "Address"));
    QStringList phones;
    for (QDomElement phone = element.firstChildElement("PublicPhone"); !phone.isNull();
         phone = phone.nextSiblingElement("PublicPhone")) {
        phones.append(leafValues(phone));
    }
    addRow(organization, "Телефон", phones.join(", "));
    addRow(organization, "Кол-во посадочных мест", field(element, "SeatsCount"));

    QStandardItem *geo = new QStandardItem("Геоданные");
    organization->appendRow(geo);
    QString latitude = field(element, "Latitude_WGS84");
    QString longitude = field(element, "Longitude_WGS84");
    const QDomElement geoData = element.firstChildElement("geoData");
    const QStringList coordinates = leafValues(geoData.firstChildElement("coordinates"));
    if (coordinates.size() == 2) {
        if (longitude.isEmpty())
            longitude = coordinates.at(0);
        if (latitude.isEmpty())
            latitude = coordinates.at(1);
    }
    addRow(geo, "Широта", latitude);
    addRow(geo, "Долгота", longitude);
}
