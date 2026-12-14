#pragma once

#if defined(_MSC_VER)
#include <QtCore/qcompilerdetection.h>

#undef QT_MAKE_CHECKED_ARRAY_ITERATOR
#undef QT_MAKE_UNCHECKED_ARRAY_ITERATOR
#define QT_MAKE_CHECKED_ARRAY_ITERATOR(iterator, size) (iterator)
#define QT_MAKE_UNCHECKED_ARRAY_ITERATOR(iterator) (iterator)
#endif
