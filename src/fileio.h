/*
 * Copyright (C) Robert Lainé & Jeremy Lainé
 * See AUTHORS file for a full list of contributors.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; version 2.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 */

#ifndef FILEIO_H
#define FILEIO_H

#include <iostream>
#include <stdexcept>

#include <QByteArray>
#include <QString>

class read_error : public std::runtime_error
{
public:
    read_error(const std::string &message) : std::runtime_error(message)
    {
        std::cout << what() << std::endl;
    }
};

class write_error : public std::runtime_error
{
public:
    write_error(const std::string &message) : std::runtime_error(message)
    {
        std::cout << what() << std::endl;
    }
};

QByteArray readFile(const QString &filename);
void writeFile(const QString &filename, const QByteArray &data);

#endif
