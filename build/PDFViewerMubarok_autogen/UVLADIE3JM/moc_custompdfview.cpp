/****************************************************************************
** Meta object code from reading C++ file 'custompdfview.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.9.1)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../src/custompdfview.h"
#include <QtGui/qtextcursor.h>
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'custompdfview.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.9.1. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN13CustomPdfViewE_t {};
} // unnamed namespace

template <> constexpr inline auto CustomPdfView::qt_create_metaobjectdata<qt_meta_tag_ZN13CustomPdfViewE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "CustomPdfView",
        "clicked",
        "",
        "position",
        "clickedWithPage",
        "pageIndex",
        "selectionChanged",
        "selection",
        "showSelectionHighlight",
        "showWidgetSelectionHighlight",
        "widgetSelection",
        "showTextBasedHighlight",
        "textBounds",
        "hideSelectionHighlight",
        "showNoteOverlay",
        "text",
        "hideNoteOverlay"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'clicked'
        QtMocHelpers::SignalData<void(const QPointF &)>(1, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QPointF, 3 },
        }}),
        // Signal 'clickedWithPage'
        QtMocHelpers::SignalData<void(int, const QPointF &)>(4, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 5 }, { QMetaType::QPointF, 3 },
        }}),
        // Signal 'selectionChanged'
        QtMocHelpers::SignalData<void(const QRectF &)>(6, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QRectF, 7 },
        }}),
        // Slot 'showSelectionHighlight'
        QtMocHelpers::SlotData<void(const QRectF &)>(8, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QRectF, 7 },
        }}),
        // Slot 'showWidgetSelectionHighlight'
        QtMocHelpers::SlotData<void(const QRectF &)>(9, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QRectF, 10 },
        }}),
        // Slot 'showTextBasedHighlight'
        QtMocHelpers::SlotData<void(const QRectF &)>(11, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QRectF, 12 },
        }}),
        // Slot 'hideSelectionHighlight'
        QtMocHelpers::SlotData<void()>(13, 2, QMC::AccessPublic, QMetaType::Void),
        // Slot 'showNoteOverlay'
        QtMocHelpers::SlotData<void(int, const QPointF &, const QString &)>(14, 2, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 5 }, { QMetaType::QPointF, 3 }, { QMetaType::QString, 15 },
        }}),
        // Slot 'hideNoteOverlay'
        QtMocHelpers::SlotData<void()>(16, 2, QMC::AccessPublic, QMetaType::Void),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<CustomPdfView, qt_meta_tag_ZN13CustomPdfViewE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject CustomPdfView::staticMetaObject = { {
    QMetaObject::SuperData::link<QPdfView::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN13CustomPdfViewE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN13CustomPdfViewE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN13CustomPdfViewE_t>.metaTypes,
    nullptr
} };

void CustomPdfView::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<CustomPdfView *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->clicked((*reinterpret_cast< std::add_pointer_t<QPointF>>(_a[1]))); break;
        case 1: _t->clickedWithPage((*reinterpret_cast< std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QPointF>>(_a[2]))); break;
        case 2: _t->selectionChanged((*reinterpret_cast< std::add_pointer_t<QRectF>>(_a[1]))); break;
        case 3: _t->showSelectionHighlight((*reinterpret_cast< std::add_pointer_t<QRectF>>(_a[1]))); break;
        case 4: _t->showWidgetSelectionHighlight((*reinterpret_cast< std::add_pointer_t<QRectF>>(_a[1]))); break;
        case 5: _t->showTextBasedHighlight((*reinterpret_cast< std::add_pointer_t<QRectF>>(_a[1]))); break;
        case 6: _t->hideSelectionHighlight(); break;
        case 7: _t->showNoteOverlay((*reinterpret_cast< std::add_pointer_t<int>>(_a[1])),(*reinterpret_cast< std::add_pointer_t<QPointF>>(_a[2])),(*reinterpret_cast< std::add_pointer_t<QString>>(_a[3]))); break;
        case 8: _t->hideNoteOverlay(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (CustomPdfView::*)(const QPointF & )>(_a, &CustomPdfView::clicked, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (CustomPdfView::*)(int , const QPointF & )>(_a, &CustomPdfView::clickedWithPage, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (CustomPdfView::*)(const QRectF & )>(_a, &CustomPdfView::selectionChanged, 2))
            return;
    }
}

const QMetaObject *CustomPdfView::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *CustomPdfView::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN13CustomPdfViewE_t>.strings))
        return static_cast<void*>(this);
    return QPdfView::qt_metacast(_clname);
}

int CustomPdfView::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QPdfView::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 9)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 9)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 9;
    }
    return _id;
}

// SIGNAL 0
void CustomPdfView::clicked(const QPointF & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 0, nullptr, _t1);
}

// SIGNAL 1
void CustomPdfView::clickedWithPage(int _t1, const QPointF & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 1, nullptr, _t1, _t2);
}

// SIGNAL 2
void CustomPdfView::selectionChanged(const QRectF & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1);
}
QT_WARNING_POP
