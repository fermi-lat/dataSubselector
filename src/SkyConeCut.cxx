/**
 * @file SkyConeCut.cxx
 * @brief Acceptance cone selection.
 * @author J. Chiang
 *
 * $Header: /nfs/slac/g/glast/ground/cvs/dataSubselector/src/SkyConeCut.cxx,v 1.11 2007/10/20 15:55:23 jchiang Exp $
 */

#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

#include "facilities/Util.h"

#include "tip/Table.h"

#include "dataSubselector/SkyConeCut.h"

namespace {

/// Format x with the fewest significant digits, from 10 to 17, that
/// std::atof reads back as exactly x.
std::string formatExactly(double x) {
   for (int precision(10); ; precision++) {
      std::ostringstream formatted;
      formatted << std::setprecision(precision) << x;
      if (precision >= std::numeric_limits<double>::max_digits10 ||
          std::atof(formatted.str().c_str()) == x) {
         return formatted.str();
      }
   }
}

} // anonymous namespace

namespace dataSubselector {

SkyConeCut::SkyConeCut(const std::string & type,
                       const std::string & unit, 
                       const std::string & value) : CutBase("SkyCone") {
   if (unit.find("deg") != 0) {
      throw std::runtime_error("dataSubselector::SkyConeCut:\n" +
                               std::string("Unsupported unit: ") + unit);
   }
   std::vector<std::string> coordSys;
   getArgs(type, coordSys);
   std::vector<std::string> coords;
   getArgs(value, coords);
   double lon = std::atof(coords.at(0).c_str());
   double lat = std::atof(coords.at(1).c_str());
   m_radius = std::atof(coords.at(2).c_str());
   if (coordSys.at(0) == "RA") {
      m_coneCenter = astro::SkyDir(lon, lat, astro::SkyDir::EQUATORIAL);
      m_ra = lon;
      m_dec = lat;
   } else if (coordSys.at(0) == "GLON") {
      m_coneCenter = astro::SkyDir(lon, lat, astro::SkyDir::GALACTIC);
      m_ra = m_coneCenter.ra();
      m_dec = m_coneCenter.dec();
   } else {
      throw std::runtime_error("dataSubselector::SkyConeCut:\n" +
                               std::string("Unsupported type: ") + type);
   }
}

void SkyConeCut::getArgs(const std::string & value, 
                         std::vector<std::string> & args) const {
   std::vector<std::string> tokens;
   facilities::Util::stringTokenize(value, "()", tokens);
   facilities::Util::stringTokenize(tokens.at(1), ",", args);
}

bool SkyConeCut::accept(tip::ConstTableRecord & row) const {
   double ra, dec;
   row["RA"].get(ra);
   row["DEC"].get(dec);
   return accept(ra, dec);
}

bool SkyConeCut::accept(const std::map<std::string, double> & params) const {
   std::map<std::string, double>::const_iterator ra;
   std::map<std::string, double>::const_iterator dec;
   if ( (ra = params.find("RA")) != params.end() &&
        (dec = params.find("DEC")) != params.end() ) {
      return accept(ra->second, dec->second);
   }
   return true;
}

bool SkyConeCut::equals(const CutBase & arg) const {
   try {
      SkyConeCut & rhs = 
         dynamic_cast<SkyConeCut &>(const_cast<CutBase &>(arg));
      return (m_ra == rhs.m_ra && m_dec == rhs.m_dec &&
              m_radius == rhs.m_radius);
   } catch (...) {
      return false;
   }
}

bool SkyConeCut::supercedes(const CutBase & cut) const {
   if (cut.type() != "SkyCone") {
      return false;
   }
   SkyConeCut & coneCut = 
      dynamic_cast<SkyConeCut &>(const_cast<CutBase &>(cut));
   double separation = m_coneCenter.difference(coneCut.m_coneCenter)*180./M_PI;
   if (m_radius <= coneCut.m_radius - separation) {
      return true;
   }
   return false;
}

void SkyConeCut::getKeyValues(std::string & type, std::string & unit,
                              std::string & value, std::string & ref) const {
   (void)(ref);
// Write the values that equals() compares, with enough digits to read
// them back exactly. A FITS string keyword value holds at most 68
// characters, so fall back to ten digits if the exact form is longer.
   value = "CIRCLE(" + formatExactly(m_ra) + "," + formatExactly(m_dec)
      + "," + formatExactly(m_radius) + ")";
   if (value.size() > 68) {
      std::ostringstream val;
      val << std::setprecision(10);
      val << "CIRCLE(" << m_ra << "," << m_dec << "," << m_radius << ")";
      value = val.str();
   }
   type = "POS(RA,DEC)";
   unit = "deg";
}

bool SkyConeCut::accept(double ra, double dec) const {
   double separation = m_coneCenter.difference(astro::SkyDir(ra, dec));
   return separation*180./M_PI <= m_radius;
}

std::string SkyConeCut::filterString() const {
   double ra(m_coneCenter.ra());
   double dec(m_coneCenter.dec());
   std::ostringstream q;
   q << std::setprecision(10);
   q << "angsep(RA,DEC," << ra << "," << dec << ") < " << m_radius;
   return q.str();
}

} // namespace dataSubselector
