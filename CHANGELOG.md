# ChangeLog

## 3.7.0 - 2026-11-30
- add ubuntu 26.10 tests (https://github.com/pni-libraries/libpninexus/pull/292)
- change update the HDRI repository url (https://github.com/pni-libraries/libpninexus/pull/294)
- fix NX_INT16 mapped to Int8, add NX_INT8, NX_POSINT, NX_NUMBER, NX_DATE_TIME and ISO8601 type names
- name xml groups without names by their types, e.g. 'entry' for 'NXentry', as the NeXus Data Writer
- create extendible xml fields for dimensions without numeric lengths, e.g. provided by datasources of the NeXus Data Writer
- resolve xml link targets with groups given by their types, e.g. '/NXentry/NXinstrument/detector/data', as the NeXus Data Writer
- fix parsing of nexus path types with digits
- create virtual datasets from xml vds tags with static maps, as the NeXus Data Writer
- add create_from_string_with_report and create_from_file_with_report returning xml elements which cannot be built from the xml only, e.g. links with target datasources
- add the opt-in NEXDATAS xml dialect: STEP fields with datasources get growing unlimited dimensions, known tag attributes, e.g. signal, axis, primary and vector, get the types of the NeXus Data Writer and links with datasources are reported instead of created
- add virtual destructors to the value and array holder interfaces of the type erasures
- pni::exception::what() returns the description (or the name) of the exception
- fix the xml chunk of growing fields without the growing dimension: 1 is inserted at the grows position
- xml link targets given by types skip dangling and external links
- name xml groups without names only by types with the NX prefix
- treat the root group without NX_class, e.g. of plain HDF5 files, as NXroot in nexus paths
- read NX_class attributes with padding (e.g. fixed-length strings) and ignore non-string NX_class attributes, add get_nx_class
- remove all '.' elements from nexus paths
- fix Version comparison operators
- xml dimensions with a rank only give extendible fields with all dimensions unlimited
- xml vds: source selections with a lower rank attribute select the trailing dimensions of the map block, the rank attribute of selections is used
- xml vds: slices without stop end after the source block in vds without lengths
- add visit_links: recursive search and get_objects do not loop on cycles of links and skip dangling links
- get_objects: '..' elements are resolved, the string overloads remove '.' elements, an empty path gives the base group, committed datatypes are ignored
- nexus path parser: '@' in file names is not an attribute separator, empty paths are allowed
- date-time strings of time_t (UTC) times are local times with the offset at that time, offsets have minutes (e.g. +0530)
- array arithmetic: operands of different sizes throw size_mismatch_error, temporary expressions (e.g. a+b in a+b+c) are stored by value
- mdarray: the converting assignment checks the sizes, operator== compares the shapes, views check their slices against the array shape
- slice: zero strides throw range_error, slice{i} selects the index i
- fix index maps and index_iterator for more than 2^31 elements and initial states, scalar::begin() const and const scalar iterators
- type erasures: copy assignment of empty arrays and value_refs, to_value of Binary, make_value of ASCII, is_convertible of non-numeric types

## 3.6.0 - 2026-08-11
- field attributes in xml builder changed to utf8 (https://github.com/pni-libraries/libpninexus/pull/283)
- add ASCII type to xml builder8 (https://github.com/pni-libraries/libpninexus/pull/285)

## 3.5.0 - 2026-08-10
- links without target skipped (https://github.com/pni-libraries/libpninexus/pull/278)
- strings in xml builder changed to utf8 (https://github.com/pni-libraries/libpninexus/pull/279)

## 3.4.0 - 2026-05-06
- add PNINEXUS_OLD_CMAKE switch  (https://github.com/pni-libraries/libpninexus/pull/271)
- change tolerance in tests  (https://github.com/pni-libraries/libpninexus/pull/269)
- compare complex number with BOOST_CHECK_CLOSE (https://github.com/pni-libraries/libpninexus/pull/268)
- add PNINEXUS_TEST_LOG_IN_FILE variable (https://github.com/pni-libraries/libpninexus/pull/265)
- update tests from macos13 to macos15 (https://github.com/pni-libraries/libpninexus/pull/264)
- add ubuntu questing tests (https://github.com/pni-libraries/libpninexus/pull/262)
- fix Warnings from the git config  (https://github.com/pni-libraries/libpninexus/pull/260)
- add debian13 tests and documentaion   (https://github.com/pni-libraries/libpninexus/pull/258)
- remove windows-2019 tests   (https://github.com/pni-libraries/libpninexus/pull/256)
- technical release for h5cpp 0.8.0 (https://github.com/ess-dmsc/h5cpp/issues/698)

## 3.3.0 - 2025-05-08
- technical release for h5cpp 0.7.0 (https://github.com/ess-dmsc/h5cpp/issues/670)

## 3.2.0 - 2023-10-11
- core sub-section removed from documentation ([#233](https://github.com/pni-libraries/libpniio/pull/233))
- checks if filter is installed added ([#231](https://github.com/pni-libraries/libpniio/pull/231))
- a filter tag added ([#229](https://github.com/pni-libraries/libpniio/pull/229))
- xml from nxsdesigner readable by xml builder ([#227](https://github.com/pni-libraries/libpniio/pull/227))
- string and char arguments added to Path constructor ([#226](https://github.com/pni-libraries/libpniio/pull/226))
- string and char arguments added to get_object ([#224](https://github.com/pni-libraries/libpniio/pull/224))

## 3.1.0 - 2023-04-24
- fs::filesystem from h5cpp used ([#212](https://github.com/pni-libraries/libpniio/pull/212))
- support for conan 2 added ([#212](https://github.com/pni-libraries/libpniio/pull/212))
- tests updated ([#208](https://github.com/pni-libraries/libpniio/pull/208) and [#211](https://github.com/pni-libraries/libpniio/pull/211))
- technical release for h5cpp 0.6.0 (https://github.com/ess-dmsc/h5cpp/issues/631)

## 3.0.4 - 2023-02-20
- fix for finding boost library ([#202](https://github.com/pni-libraries/libpniio/pull/202))

## 3.0.3 - 2023-01-11
- relax checks for NeXus names to camel notation ([#199](https://github.com/pni-libraries/libpniio/pull/199))

## 3.0.2 - 2023-01-04
- fixes for windows added ([#195](https://github.com/pni-libraries/libpniio/pull/195))
- windows tests added ([#195](https://github.com/pni-libraries/libpniio/pull/195))
- technical release for libh5cpp v0.5.2 (https://github.com/ess-dmsc/h5cpp/issues/616)

## 3.0.1 - 2022-05-24
- technical release for libh5cpp v0.5.1 (https://github.com/ess-dmsc/h5cpp/issues/602)

## 3.0.0 - 2022-05-05
- add PNINEXUS_ prefix to libpninexus macros ([#183](https://github.com/pni-libraries/libpniio/pull/183))
- update template parameter names ([#181](https://github.com/pni-libraries/libpniio/pull/181))
- add documentation versioning ([#161](https://github.com/pni-libraries/libpniio/pull/161), [#171](https://github.com/pni-libraries/libpniio/pull/171))
- merge cmake submodule to the main repository ([#168](https://github.com/pni-libraries/libpniio/pull/168))
- add EBool type ([#166](https://github.com/pni-libraries/libpniio/pull/166))
- update core examples in the documentation ([#151](https://github.com/pni-libraries/libpniio/pull/151))
- adopt code to the newer boost version ([#154](https://github.com/pni-libraries/libpniio/pull/154))
- adopt code to libh5cpp >= v0.5.0 (required) ([#162](https://github.com/pni-libraries/libpniio/pull/162))


## 2.0.0 - 2021-07-05
- merge pniio and pnicore to pninexus
- move 'pni/core/' and 'pni/io/' to 'pni'
- move pni::io and pni::core to pni namespace
- change char * parameter types to std::string

## 1.3.2 - 2021-07-05
- creating string arrays with an empty dimension fixed ([#132](https://github.com/pni-libraries/libpniio/pull/132))
- checks if field/group exist ([#133](https://github.com/pni-libraries/libpniio/pull/133))

## 1.3.1 - 2021-02-20
- HDF5_version attribute changed to HDF5_Version ([#121](https://github.com/pni-libraries/libpniio/pull/121))
- NeXus_version attribute removed ([#121](https://github.com/pni-libraries/libpniio/pull/121))

## 1.3.0 - 2021-02-15
- string are stored in the scalar dataspace by default ([#115](https://github.com/pni-libraries/libpniio/pull/115))
- xml_to_nexus: when data is not provided a field of rank 1 and size 0 is created by default ([#31](https://github.com/pni-libraries/libpniio/pull/31))
