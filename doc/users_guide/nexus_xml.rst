===========
XML support
===========

NeXus files can grow quite complex it would be rather tedious to express
the structure of such a file entirely in code. 
*libpninexus* provides a way to create NeXus structures from XML. Like HDF5, 
XML structures data in a tree like hierarchy, making it the perfekt ASCII 
representation for a NeXus file. 

Generating objects
==================

The XML content can come from two sources 

* a file 
* or from a string. 

Using the XML interface is rather simple. Consider that we have the structure
of the file expressed as XML and stored in a file :file:`file_structure.xml`
using this is simply  

.. code-block:: cpp

   hdf5::node::Group root_group = file.root(); 
   
   nexus::xml::create_from_file(root_group,"file_structure.xml");
   
Alternatively you could use XML content from a string 

.. code-block:: cpp

   hdf5::node::Group instrument = hdf5::node::get_node(root_group,"/entry/instrument");
   
   std::string detector_struct = create_detector_structure();
   nexus::xml::create_from_string(instrument,detector_struct); 

As can be seen from this example the XML data must not contain the entire 
file structure. Instead it would be possible to provide separate XML files 
with different components of the file. 
Consider here for instance the following files 

+-------------------------+-----------------------------+
| file                    | content description         |
+=========================+=============================+
| :file:`basic_file.xml`  | the basic file structure    |
+-------------------------+-----------------------------+
| :file:`detector_1d.xml` | structure for a 1d detector |
+-------------------------+-----------------------------+
| :file:`detector_2d.xml` | structure for a 2d detector |
+-------------------------+-----------------------------+
   
Code which uses this setup could look like this

.. code-block:: cpp

   hdf5::file::File file = ... ;
   hdf5::node::Group root_group = file.root(); 
   
   nexus::xml::create_from_file(root_group,"basic_file.xml");
   hdf5::node::Group instrument = hdf5::node::get_node(root_group,"/entry/instrument");
   
   switch(detector_setup)
   {
      case DetectorType::LINEAR:
         nexus::xml::create_from_file(instrument,"detector_1d.xml");
         break;
      case DetectorType::AREA:
         nexus::xml::create_from_file(instrument,"detector_2d.xml");
   }
   


It should be mentioned that currently *libpninexus* does not use a validating 
parser which makes error detection rather difficult. 


XML of the NeXus Data Writer
============================

Since version 3.7.0 *libpninexus* also reads the XML configurations of the
`NeXus Data Writer <https://nexdatas.github.io/nxsdatawriter>`_ (nexdatas),
e.g. merged components of the NeXus Configuration Server:

* the type names ``NX_INT8``, ``NX_POSINT`` (``uint64``), ``NX_NUMBER``
  (``float64``), ``NX_DATE_TIME`` and ``ISO8601`` (strings),
* groups without a ``name`` attribute, which are named by their types
  without the ``NX`` prefix, e.g. ``entry`` for ``NXentry``,
* dimensions without numeric lengths, e.g. lengths provided by datasources,
  which give extendible fields with an initial length 0,
* link targets with groups given by their types, e.g.
  ``/NXentry/NXinstrument/detector/data``,
* virtual datasets defined by ``vds`` tags with static maps.

Fields with datasources are created without data. Their data are written
later, e.g. by the NeXus Data Writer or nxsblisswriter.

Virtual datasets
----------------

A ``vds`` tag creates a virtual dataset. Every ``map`` describes a block of
it, e.g.

.. code-block:: xml

   <vds name="data" type="NX_INT32" units="counts">
     <dimensions rank="2">
       <dim index="1" value="10"/>
       <dim index="2" value="5"/>
     </dimensions>
     <map target="scan_00001.h5://entry/data">
       <dimensions rank="2">
         <dim index="1" value="5"/>
         <dim index="2" value="5"/>
       </dimensions>
     </map>
     <map filename="scan_00002.h5" fieldpath="/entry/data">
       <dimensions rank="2">
         <dim index="1" value="5"/>
         <dim index="2" value="5"/>
       </dimensions>
     </map>
   </vds>

* The source of a map is given by ``target``, i.e. ``file.h5://path``,
  ``file.h5::/path``, ``h5file:/...`` or ``/path`` in the same file, or by
  ``filename`` and ``fieldpath`` (``/data`` by default).
* Maps without a ``selection`` are stacked along the first dimension.
  A ``selection`` with ``slab`` (``offset``, ``block``, ``count``,
  ``stride``) or ``slice`` (``start``, ``stop``, ``step``) tags places the
  block in the virtual dataset. Indices are 1-based.
* A ``sourceview`` with ``dimensions`` and a ``selection`` selects a part of
  the source dataset, otherwise the whole source is used.
* Lengths of the virtual dataset which are missing or are not numbers are
  computed from the maps.

Maps with datasources are filled during the scan, so a ``vds`` with such
a map is not created. Virtual datasets require HDF5 1.10 or newer.

Skipped elements
----------------

Elements which cannot be built from the XML only, i.e. links with target
datasources and virtual datasets with maps filled during the scan, are not
created. :cpp:func:`create_from_string_with_report` and
:cpp:func:`create_from_file_with_report` create the same objects as
:cpp:func:`create_from_string` and :cpp:func:`create_from_file` and return
the skipped elements

.. code-block:: cpp

   nexus::xml::SkippedObjects skipped =
       nexus::xml::create_from_string_with_report(root_group, xml);
   for(const auto &object: skipped)
   {
     // e.g. "link", "/entry/data/pixel_mask",
     //      "link target provided by a datasource", "<link ...>...</link>"
     std::cout << object.tag << " " << object.path << " "
               << object.reason << " " << object.xml << std::endl;
   }

``xml`` contains the skipped element, so the caller can create the object
when the data of its datasources are known.

The nexdatas dialect
--------------------

A few objects of the NeXus Data Writer differ from the objects created by
*libpninexus* from the same XML. To keep the files of existing users
unchanged, they are created only with the opt-in ``NEXDATAS`` dialect

.. code-block:: cpp

   nexus::xml::create_from_string_with_report(root_group, xml,
                                              nexus::xml::Dialect::NEXDATAS);

+-------------------------------------+--------------------+------------------------+
| XML                                 | ``PNINEXUS``       | ``NEXDATAS``           |
|                                     | (default)          |                        |
+=====================================+====================+========================+
| STEP field with a datasource and    | shape ``(4, 5)``,  | shape ``(0, 4, 5)``,   |
| dimensions ``4`` and ``5``          | maximum shape      | all dimensions         |
|                                     | ``(unlimited, 5)`` | unlimited, chunk       |
|                                     |                    | ``(1, 4, 5)``          |
+-------------------------------------+--------------------+------------------------+
| ``<strategy mode="STEP"             | ignored            | the growing dimension  |
| grows="2"/>``                       |                    | is the second one      |
+-------------------------------------+--------------------+------------------------+
| STEP string field with a datasource | scalar             | shape ``(0,)``,        |
|                                     |                    | unlimited              |
+-------------------------------------+--------------------+------------------------+
| ``signal``, ``axis``, ``offset``,   | strings            | 64-bit integers        |
| ``stride``, ``restricts``,          |                    |                        |
| ``minOccus``, ``maxOccus``          |                    |                        |
+-------------------------------------+--------------------+------------------------+
| ``primary``                         | string             | 32-bit integer         |
+-------------------------------------+--------------------+------------------------+
| ``ignoreExtraGroups``,              | strings            | booleans               |
| ``ignoreExtraFields``,              |                    |                        |
| ``ignoreExtraAttributes``           |                    |                        |
+-------------------------------------+--------------------+------------------------+
| ``vector``                          | string             | array of floats        |
+-------------------------------------+--------------------+------------------------+
| link with a ``target`` and          | created with       | skipped, the target is |
| a datasource                        | the target         | provided by the        |
|                                     |                    | datasource             |
+-------------------------------------+--------------------+------------------------+
| field text with ``$datasources.``   | written as data    | not written            |
+-------------------------------------+--------------------+------------------------+

Attribute values which are not numbers are written as strings, e.g.
``signal="data"`` of an ``NXdata`` group. A ``chunk`` tag of a STEP field
can omit the growing dimension.

In Python, i.e. python-pninexus, the functions are available as

.. code-block:: python

   skipped = nexus.create_from_string_with_report(root, xml, "nexdatas")


NeXus XML tags
==============

.. attention:: 

   Currently the entire content is described in the NeXus serialization 
   documentation. Either need a link here or we have to provide a 
   copy in this documentation. 

