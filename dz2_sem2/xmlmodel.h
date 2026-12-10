#ifndef XMLMODEL_H
#define XMLMODEL_H

#include <QStandardItemModel>

class QDomElement;

class XmlModel : public QStandardItemModel
{
public:
    explicit XmlModel(QObject *parent = nullptr);
    explicit XmlModel(const QString &fileName, QObject *parent = nullptr);
    QString error() const;

private:
    void addOrganizations(const QDomElement &element, QStandardItem *fileItem);
    void addOrganization(const QDomElement &element, QStandardItem *fileItem);
    QString errorMessage;
};

#endif
