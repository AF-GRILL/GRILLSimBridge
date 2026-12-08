[![DISPluginLogo](Resources/Icon128.png)](https://www.af-grill.com/)

# Getting Started

- This plugin was made for Unreal Engine 5
- Clone this repository
- Put the unpacked plugin folder in the 'Plugins' folder for the desired project.
  - The plugins folder should be located in the root directory of the project. If not, create one.
- Launch the project and allow Unreal to rebuild needed modules.
- The GRILL DIS for Unreal plugin should be enabled upon the project opening.

# Required Actors

- Certain actors are required to be in a given level in order for the plugin to work as desired. These are listed below:
  - _**NOTE:**_ Only one of each unique actor type listed below should be in a single level.

![GeoReferencingSystemActor](Resources/ReadMeImages/GeoReferencingSystemActor.png)

- The GeoReferencingSystem actor is required in a level and can be found from the GeoReference Plugin by Epic Games. This plugin should be included when the GRILL DIS for Unreal plugin is installed and it should be enabled by default.
  - This actor stores the Origin Location in real world coordinates in either LLA or in Projected CRS. This is used for conversions between real world coordinated and Unreal Engine coordinates.
    - The website <http://epsg.io/> can be used for getting Projected CRS locations.
    - More information on the actor itself can be retrieved at [Unreal Engine's Georeferencing Documentation](https://docs.unrealengine.com/4.27/en-US/BuildingWorlds/Georeferencing/)

![DistributedGameManagerActor](Resources/ReadMeImages/DistributedGameManagerActor.png)

- The Distributed Game Manager actor is also required in the level and is built into the GRILL DIS for Unreal plugin.
  - This actor stores the DIS Enumeration to class mappings, the HLA object subscription mappings, and other various DIS and HLA information.
  - More information on the actor itself can be found in the [**Distributed Game Manager section**](#distributed-game-manager) below

# Implemented DIS PDUs

The GRILL DIS for Unreal plugin currently supports the below PDUs:

- Designator
- Detonation
- Electromagnetic Emissions
- Entity State
- Entity State Update
- Fire
- Remove Entity
- Signal
- Start Resume
- Stop Freeze

If additional PDU support is desired a few steps need to be taken:

1. Make a new Unreal Engine C++ class to contain the PDU information
    - This class will act as a container for the OpenDIS library version of the PDU. It will allow for interoperability between the PDUs and Unreal Engine.
2. In the PDU Processor class, add in a new case into the "ProcessDISPacket" function for processing the new PDU type.
3. In the Distributed Game Manager class, add in a new function for handling logic the received PDU needs to perform.

# Setting Up an Empty Project

If creating a new project using the GRILL DIS for Unreal plugin, the following steps can be performed to set it up with DIS and HLA capabilities.
_**Additional info for all of these topics can be found in their respective sections below.**_

> **Receiving DIS**

1. Place a single Distributed Game Manager actor into the level
    - This actor can be searched for via the "Place Actors" window in Unreal Engine.
2. Select the Distributed Game Manager and go to the GRILL DIS -> DIS section in the Details panel
    - Alter the network parameters according to the needs for the project.
    - The receive sockets are utilized to handle incoming DIS network packets.
        - **NOTE:** These receive sockets can be opened through the Distributed Game Manager or manually via the UDP Subsystem.
3. Place a single Geo Referencing System actor into the level
    - This actor can be searched for via the "Place Actors" window in Unreal Engine.
4. On the Geo Referencing System, set the "Origin Location" variable to the geospatial location that the Unreal Engine origin is desired to be at.
5. Make custom Unreal Engine actors for all DIS entities the project is expected to receive and handle.
    - Attach a [DIS Receive Component](#dis-receive-actor-component) to all of the actors that are going to be DIS entities and set the parameters on the component accordingly.
        - This component contains events for handling incoming DIS information.
6. Create a custom [DIS Enumeration Mapping asset](#dis-enumeration-mappings) that maps DIS entity types to the custom Unreal Engine actors made in step 5.
7. On the Distributed Game Manager, set the "DIS Enumeration Mapping" variable on it to the DIS Enumeration Mapping asset made in step 6.

> **Sending DIS**

1. Place a single Distributed Game Manager actor into the level
2. Select the Distributed Game Manager and go to the GRILL DIS -> DIS section in the Details panel
    - Alter the network parameters according to the needs for the project.
    - The send sockets are utilized to emit DIS network packets.
        - **NOTE:** These send sockets can be opened through the Distributed Game Manager or manually via the UDP Subsystem.
3. Place a single Geo Referencing System actor into the level
4. On the Geo Referencing System, set the "Origin Location" variable to the geospatial location that the Unreal Engine origin is desired to be at.
5. Make custom Unreal Engine actors for all DIS entities the project is expected to receive and handle.
    - Attach a [DIS Send Component](#dis-send-actor-component) to all of the actors that are going to be DIS entities and set the parameters on the component accordingly.
        - This component will emit DIS PDUs using opened send sockets.

> **HLA**

1. Go to Edit -> Project Settings and then scroll down to the Plugins section and select 'GRILL DIS Settings' ([**GRILL DIS for Unreal Project Settings**](#grill-dis-project-settings)).
2. Add all FOMs that are going to be used into the FOM File Paths array.
3. Click the 'Generate FOM Data Types' button to generate structs, enums, and classes for all of the objects, interactions, and data types listed in the FOMs.
4. Close the project and recompile the plugin.
    - **NOTE:** This can be done manually through the project's Visual Studio solution or forced to be done on next project open through deleting the Binaries and Intermediate folder within the GRILL DIS for Unreal plugin folder.
5. Place a single Distributed Game Manager actor into the level
6. Select the Distributed Game Manager and go to the GRILL DIS -> HLA section in the Details panel
    - Alter the network parameters according to the needs for the project.
7. Make custom Unreal Engine actors for all HLA objects the project is expected to receive and handle.
    - Attach an [HLA Receive Component](#hla-receive-actor-component) to all of the actors that are going to be HLA objects.
        - This component contains events for handling incoming HLA information.
8. Create a custom HLA Object Handle Mapping asset that maps HLA objects to the custom Unreal Engine actors made in step 7.
9. On the Distributed Game Manager, set the "HLA Subscription Mapping" variable on it to the HLA Object Handle Mapping asset made in step 8.
10. To send HLA, create Unreal Engine actors for each HLA object that is desired to be sent.
    - **NOTE:** If an actor is not desired to represent an HLA object, an actor-less HLA Object class can be created via [HLA Federate Subsystem's](#hla-federate-subsystem) Register Owned Object function.
    - Attach an [HLA Send Component](#hla-send-actor-component) to all of the actors and configure the component settings.
        - Get the [HLA Object Data class](#hla-data-classes) from the HLA Send Component, update the attribute values on it as desired, and call its Update Attribute Values function to send data.
            - **NOTE:** This class is not set until a Federation Execution is joined. The HLA Send Component has an event on it to notify when this occurs

> **DIS General Flow**

- The DIS side of the plugin maintains a mapping within the DIS Entity Manager Subsystem (see the [**DIS Entity Manager Subsystem section**](#dis-entity-manager-subsystem) below) that maps DIS Entity IDs to Unreal actors that exist in the current level.
- When an EntityStatePDU is received, it gets parsed and info it contains is utilized to check the mapping.
  - If a match is found:
    - An actor for the EntityStatePDU already exists in the level and is notified about the new information.
  - If a match is not found:
    - The Distributed Game Manager looks in the DIS Enumeration Mapping asset attached to it for what actor should represent this new entity.
      - If an entity type is found in the DIS Enumeration Mapping asset that matches the entity type contained in the EntityStatePDU, the corresponding actor is spawned.
      - Otherwise nothing is done.

> **HLA General Flow**

- The HLA side of the plugin maintains mappings within the HLA Federate Subsystem (see the [**HLA Federate Subsystem section**](#hla-federate-subsystem) below) that maps HLA object and interaction handles to their Unreal data classes.
- These data classes store their attributes, parameters, and respective handles.
- The data classes are generated from the data contained in the FOM(s), which Unreal Engine is told about via the [**GRILL DIS for Unreal Project Settings**](#grill-dis-project-settings).
- When an object is discovered or an interaction is received:
  - Objects get a [data class](#hla-data-classes) created for them and an actor spawned in if an actor representation was set up in the HLA Handle Mappings. An event is broadcast on the HLA Federate Subsystem notifying that an object was received.
  - Interactions get a [data class](#hla-data-classes) created for them and then an event is broadcast on the HLA Federate Subsystem notifying that an interaction was received.
  - Directed interactions broadcast an event on the object the interaction is directed to notifying that a directed interaction was received.
- When an object attribute update is received:
  - Its data class is looked up in the mapping contained by the HLA Federate Subsystem and forwarded to it if one is found.

# GRILL DIS Project Settings

- The GRILL DIS for Unreal plugin has project settings that are used when setting up HLA.
- Open Unreal Engine's Project Settings and go to Plugins -> GRILL DIS Settings to access them.
- The current HLA settings are:
  - FOM File Paths
    - The file paths for the FOMs that this HLA Federate should know about.
    - FOMs are loaded in array order. Duplicate data type entries are ignored. Duplicate Objects and Interactions have their attributes and parameters unioned.
  - Generate FOM Data Types
    - Button that informs the plugin that all FOMs are set and code associated for them is good to be generated.
    - Classes will be generated for each HLA object and interaction.
    - Structs will be generated for Fixed and Variant Records. Also generates structs for Array Types that store arrays, Fixed Records, or Variant Records.
    - Enums will be generated for each list Enum data type.
    - All classes, structs, and enums are Unreal Engine blueprint friendly.
    - The generated files get placed in the GRILL DIS plugin folder under ./Source/DISRuntime/Generated.
    - **NOTE:** After generating the code for the FOM, the code will need to be built. This can be done manually through the project's Visual Studio solution or forced to be done on next project open through deleting the Binaries and Intermediate folder within the GRILL DIS for Unreal plugin folder.

![ProjectSettings](Resources/ReadMeImages/ProjectSettings.png)

# UDP Subsystem

- The UDP Subsystem is what is used to control UDP socket connections.
- It can be accessed via blueprints through getting the 'UDPSubsystem'.
- Notable functions:
  - Any Connected Sockets
  - Open Receive Socket
  - Close All Receive Sockets
  - Close All Send Sockets
  - Close Receive Socket
  - Close Send Socket
  - Get Connected Receive Socket IDs
  - Get Connected Send Socket IDs
  - Open Send Socket

![UDPFunctions](Resources/ReadMeImages/UDPFunctions.png)

- Contains event bindings for:
  - On Received Bytes
  - On Receive Socket Closed
  - On Receive Socket Opened
  - On Send Socket Closed
  - On Send Socket Opened

![UDPEvents](Resources/ReadMeImages/UDPEvents.png)

# PDU Processor Subsystem

- The PDU Processor Subsystem is what is used to convert received bytes to their appropriate DIS PDU struct.
- It can be accessed via blueprints through getting the 'PDUProcessor'
- Notable functions:
  - Process DIS Packet

![PDUFunctions](Resources/ReadMeImages/DIS/PDUFunctions.png)

- Contains event bindings for notifying when a specific PDU type has been processed for all different PDU types currently implemented.

![PDUEvents](Resources/ReadMeImages/DIS/PDUEvents.png)

# DIS Entity Manager Subsystem

- The DIS Entity Manager Subsystem is what is used to keep track of DIS entities in the sim and to delegate received PDUs to the associated entity.
- It can be accessed via blueprints through getting the 'DISEntityManager'
- Notable functions:
  - Add DIS Entity to Map
  - Events for handling every PDU type currently implemented.
  - Event for managing dead reckoning on all entities in the level.
  - Remove DIS Entity from Map

![DISManagerFunctions](Resources/ReadMeImages/DIS/DISManagerFunctions.png)

- Contains event bindings for received PDUs that are not associated with a specific entity.

![DISManagerEvents](Resources/ReadMeImages/DIS/DISManagerEvents.png)

# HLA Federate Subsystem

- The HLA Federate Subsystem is responsible for tying HLA Federate Ambassador callbacks into Unreal Engine.
- It can be accessed via blueprints through getting the 'HLAFederateSubsystem'
- Notable functions:
  - Bind to Interaction
  - Create Interaction
  - Register Owned Object
  - Unbind from Interaction

![FederateSubsystemFunctions](Resources/ReadMeImages/HLA/FederateSubsystemFunctions.png)

- Contains event bindings for:
  - Discovering objects
  - Federate subsystem ready

![FederateSubsystemEvents](Resources/ReadMeImages/HLA/FederateSubsystemEvents.png)

# HLA RTI Subsystem

- The HLA RTI Subsystem is responsible for tying HLA RTI Ambassador callbacks into Unreal Engine.
- It can be accessed via blueprints through getting the 'HLARTISubsystem'
- Notable functions:
  - Connect RTI
    - **NOTE:** No RTI Subsystem reference is needed to access this function in blueprints. It's available as an independent function to allow for the async call.
  - Connect RTI and Join Federation Execution
    - **NOTE:** No RTI Subsystem reference is needed to access this function in blueprints. It's available as an independent function to allow for the async call.
  - Create And Join Federation Execution
  - Create And Join Federation Execution With MIM
  - Create Federation Execution
  - Create Federation Execution With MIM
  - Destroy Federation Execution
  - Disconnect RTI
  - Get Federation Joined
  - Get RTI Connected
  - Join Federation Execution
  - Resign Federation Execution

![ConnectRTIFunctions](Resources/ReadMeImages/HLA/ConnectRTIFunctions.png)

![RTISubsystemFunctions](Resources/ReadMeImages/HLA/RTISubsystemFunctions.png)

- Contains event bindings for:
  - Federation Execution Updated
  - RTI Connection Updated

![RTISubsystemEvents](Resources/ReadMeImages/HLA/RTISubsystemEvents.png)

# Distributed Game Manager

- The Distributed Game Manager is responsible for creating/removing DIS entities as packets are processed by the PDU Processor Subsystem. It also informs the appropriate DIS Entities when DIS packets are received that impact them. This is done through notifying their associated DIS Component.
  - It also handles broadcasting events for received PDUs that are not associated with a specific entity (Ex: Detonation PDUs with NO_SPECIFIC_ENTITY set as the Munition ID).
- The Distributed Game Manager has the following settings:
  - **DIS Enumeration Mappings**: Contains desired actor to DIS Enumeration mappings.
    - _**NOTE:**_ The actors tied to DIS Enumerations have to implement the DIS Interface supplied by the GRILL DIS for Unreal plugin and also should have a DIS Receive Component attached to them. Implement the DIS Interface functions to return the associated DIS component of the actor. Refer to the [_**DIS Interface**_](#dis-interface) section below.
  - **Exercise ID**: The exercise ID of the DIS sim this project will be associated with.
  - **Site ID**: The site ID of this DIS sim.
  - **Application ID**: The application ID of this DIS sim.
  - **Auto Connect Send Addresses**: Whether or not the UDP socket(s) for sending DIS packets should be auto connected.
  - **Auto Connect Send Sockets**: The send sockets to automatically setup if 'Auto Connect Send Addresses' is enabled.
    - IP Address
      - The IP address to send DIS packets on. Should be a Multicast address if the socket connection type is set to Multicast.
    - Port
      - The port to send DIS packets on.
    - Send Socket Connection Type
      - The type of send socket to use. Options are: Broadcast, Multicast, and Unicast.
    - Multicast Ttl
      - The time to live for a packet if being sent with Multicast.
    - Socket Description
      - Friendly description for the the socket.
    - Buffer Size
      - The max buffer size for this socket.
  - **Auto Connect Receive Addresses**: Whether or not the UDP socket(s) for receiving DIS packets should be auto connected.
  - **Auto Connect Receive Sockets**: The receive sockets to automatically setup if 'Auto Connect Receive Addresses' is enabled.
    - IP Address
      - The IP address to receive DIS packets on. Should be a Multicast address if the socket connection type is set to Multicast.
      - _**NOTE:**_ An IP address of 0.0.0.0 will listen to all incoming DIS packets for broadcast connections.
    - Port
      - The port to receive DIS packets on.
    - Socket Description
      - Friendly description for the the socket.
    - Buffer Size
      - The max buffer size for this socket.
    - Use Multicast
      - Whether or not this socket will be receiving Multicast connections.
    - Allow Loopback
      - Whether or not to receive packets that originate from our local IP.
    - Receive Data on Game Thread
      - Whether or not this socket should receive data on the game thread. Will receive on its own thread if set to false.

  - **HLA Handle Mappings**: Contains settings for HLA objects and interactions that will be handled by this Federate.
    - _**NOTE:**_ The actors tied to HLA objects have to implement the HLA Interface supplied by the GRILL DIS for Unreal plugin and also should have an HLA Receive Component attached to them. Implement the HLA Interface functions to return the associated HLA component of the actor. Refer to the [_**HLA Interface**_](#hla-interface) section below.
  - **Auto Connect RTI**: Whether or not the RTI should be auto connected to.
  - **Federate Name**: The unique identifier name to give to this Unreal Engine Federate. Non-unique names will be attempted to make unique on connecting to the RTI.
  - **Federate Type**: The name for the type of Federate this is.
  - **Federation Name**: The name of the Federation that this Federate should join.
  - **Additional FOM Modules**: All of the FOMs that this Federate cares about. The RTI reads these files to know what it needs to establish. File paths should be relative to the machine the RTI is running on.
  - **Configuration Name**: Name of an RTI-defined configuration to use. May be empty to use the RTI's default.
  - **RTI Address**: RTI address, in whatever format the RTI expects (ex: "host:port").
  - **Additional Settings**: RTI-specific additional settings. Format is defined by the RTI implementation.

![DistributedGameManagerSettings](Resources/ReadMeImages/DistributedGameManagerSettings.png)

- The Distributed Game Manager can be accessed via a static function called 'GetDistributedGameManager'.
  - _**NOTE**_: This function performs a 'Get All Actors of Class' behind the scenes. Perform this function as little as possible.
  - This function returns the Distributed Game Manager in the current level if one is found. If none or multiple are found, null is returned and an appropriate message is logged.
- The Distributed Game Manager contains:
  - Listing of DIS Entities and their associated enumeration. This is loaded from the DIS Class Enum Mappings that needs to be set on the Distributed Game Manager once it is placed in the level.
  - Listing of Entity IDs and their active DIS Entities in the world. This is a living list that is added to/removed from as new packets are received.
  - The DIS exercise, site, and application IDs.
- Notable functions:
  - Get Application ID
  - Get Exercise ID
  - Get Site ID
  - Set Application ID
  - Set Exercise ID
  - Set Site ID

![DistributedGameManagerFunctions](Resources/ReadMeImages/DistributedGameManagerFunctions.png)

- Contains event bindings for:
  - Application ID Updated
  - Exercise ID Updated
  - Site ID Updated

![DistributedGameManagerEvents](Resources/ReadMeImages/DistributedGameManagerEvents.png)

# DIS Receive Actor Component

![DISReceiveComponent](Resources/ReadMeImages/DIS/DISReceiveComponent.png)

- The DIS Receive Component is responsible for handling all receive DIS functionality and DIS PDU updates for its associated DIS Entity.
- Handles dead reckoning and ground clamping updates.
  - Automatically handles both of these in C++.
- Contains various DIS related variables.
- Notable functions:
  - Ground Clamping
    - Default implemented behavior line traces toward the earth using NED vectors. Returns a single hit point for ground clamping location.
    - Returns an array of transforms in case custom implementation want multiple points.
    - Can be overriden in blueprints for a custom implementation.
- Contains event bindings for:
  - Receiving each type of DIS Entity PDU currently implemented.
  - Dead reckoning update
  - Ground clamping update

![DISReceiveComponentEvents](Resources/ReadMeImages/DIS/DISReceiveComponentEvents.png)

- Has variables for:
  - Most Recent Entity State PDU
  - Dead Reckoning Entity State PDU
    - This is an Entity State PDU whose information has been updated with the most recent Dead Reckoning information.
  - Latest Entity State PDU Timestamp
  - Spawned From Network
    - Whether or not this entity was spawned from the network.
  - Entity Type _(Blueprint Read Only)_
    - This record specifies the kind of entity, the country of design, the domain, the specific identification of the entity, and any extra information necessary for describing the entity.
    - This value gets set when an Entity State PDU or Entity State Update PDU is received for the associated entity.
  - Entity ID _(Blueprint Read Only)_
    - This record specifies the site ID, application ID, and entity ID fields. They combine to form a unique identifier of the entity in the exercise.
    - This value gets set when an Entity State PDU or Entity State Update PDU is received for the associated entity.
  - Entity Force ID _(Blueprint Read Only)_
    - This field distinguishes the different teams or sides in a DIS exercise.
    - This value gets set when an Entity State PDU or Entity State Update PDU is received for the associated entity.
  - Entity Marking _(Blueprint Read Only)_
    - This record is used to specify the friendly name of the entity to be interpreted for display.
    - This value gets set when an Entity State PDU or Entity State Update PDU is received for the associated entity.
  - DIS Timeout
    - How long to wait in seconds after an Entity State PDU is received before deleting. Gets refreshed after an Entity State PDU is received.
  - DIS Culling Mode
    - Culls DIS packets based on settings
      - Options:
        - None
        - Cull Dead Reckoning
          - Cull Dead Reckoning updates. Distance updates get culled at is dictated by the 'DIS Culling Distance' variable.
        - Cull All
          - Currently only culls Dead Reckoning updates.
  - DIS Culling Distance
    - The distance away from the camera that entities will start to have DIS packets culled.
  - Perform Dead Reckoning
    - Whether or not dead reckoning should be performed.
  - Perform Dead Reckoning Smoothing
    - Whether or not to smooth location/rotation changes after receiving a new Entity State update. Prevents entity teleporting.
  - Dead Reckoning Smoothing Period Seconds
    - Time in seconds that smoothing should take place.
  - Perform Ground Clamping
    - Performs ground clamping based on settings
      - Options:
        - None
        - Ground Clamp with DIS Options
          - Perform ground clamping. Ignore ground clamping for munitions and non-ground entity types.
        - Always Ground Clamp
          - Always perform ground clamping regardless of entity type.
  - Ground Clamping Collision Channel
    - The collision channel that should be used for ground clamping.

![DISReceiveComponentSettings](Resources/ReadMeImages/DIS/DISReceiveComponentSettings.png)

# HLA Receive Actor Component

![HLAReceiveComponent](Resources/ReadMeImages/HLA/HLAReceiveComponent.png)

- The HLA Receive Component is responsible for handling all receive HLA functionality and HLA attribute updates for its associated HLA object.
- Notable functions:
  - Get HLA Object Data

![HLAReceiveComponentEvents](Resources/ReadMeImages/HLA/HLAReceiveComponentFunctions.png)

# DIS Send Actor Component

![DISSendComponent](Resources/ReadMeImages/DIS/DISSendComponent.png)

- The DIS Send Component handles basic sending DIS functionality for its associated DIS Entity.
- Contains various DIS related variables.
- Notable functions:
  - CalculateAngularVelocity
    - Calculates the angular velocity for the entity that the component is attached to. Angular velocity is in terms of radians per second.
  - CalculateBodyLinearVelocityAndAcceleration
    - Calculates the Linear Velocity and Linear Acceleration of the entity that this component is attached to. Calculates them in terms of entity body coordinates.
  - CalculateECEFLinearVelocityAndAcceleration
    - Calculates the Linear Velocity and Linear Acceleration of the entity that this component is attached to. Calculates them in terms of ECEF world coordinates.
  - Form Entity State PDU
    - Uses all known information to form an ESPDU for the associated DIS Entity.
  - Set Dead Reckoning Algorithm
    - Used to update the dead reckoning algorithm during runtime.
  - Set Entity Appearance
    - Used to update the entity appearance during runtime.
  - Set Entity Capabilities
    - Used to update the entity capabilities during runtime.
  - Send Entity State PDU
    - Default implemented behavior tries to send out an Entity State or Entity State Update PDU based on Entity State PDU Sending Mode variable.
    - Called on tick as thresholds need consistently checked.

![DISSendComponentFunctions](Resources/ReadMeImages/DIS/DISSendComponentFunctions.png)

- Has variables for:
  - Most Recent Entity State PDU
  - Dead Reckoning Entity State PDU
    - This is an Entity State PDU whose information has been updated with the most recent Dead Reckoning information.
  - Entity Type
    - This record specifies the kind of entity, the country of design, the domain, the specific identification of the entity, and any extra information necessary for describing the entity.
    - This value should be set on the component and will be used when sending automatic PDU updates.
    - _**NOTE**_: The checkbox to the left of the Entity Type fields has no functionality in the DIS Send component outside of being able to edit the variable. This checkbox is used for Entity Type wildcards and only has functionality when receiving Entity Type info.
  - Entity ID
    - This record specifies the ID of the associated entity fields. When sending, this can be combined with the Site ID and Application ID stored in the Distributed Game Manager to form the unique identifier of the entity in the exercise.
    - This value should be set on the component and will be used when sending automatic PDU updates.
  - Entity Force ID
    - This field distinguishes the different teams or sides in a DIS exercise.
    - This value should be set on the component and will be used when sending automatic PDU updates.
  - Entity Marking
    - This record is used to specify the friendly name of the entity to be interpreted for display.
    - This value should be set on the component and will be used when sending automatic PDU updates.
  - DIS Heartbeat Seconds
    - How often a new PDU update should be sent out.
    - Utilized if Dead Reckoning Thresholds are not clipped.
  - Entity State PDU Sending Mode
    - Mode that the send component should be in.
    - Options:
      - None
        - Don't send any automatic Entity State or Entity State Update PDU updates.
      - Entity State PDU
        - Automatically send out Entity State PDU updates.
        - Will send out a new PDU when a Dead Reckoning Threshold is clipped, the DIS heartbeat expires, when the Dead Reckoning algoritm is changed, when the entity Capabilities are changed, when the entity Appearance is changed, or when the entity expires in the world.
      - Entity State Update PDU
        - Automatically send out Entity State Update PDU updates.
        - Will send out a new PDU when a Dead Reckoning Threshold is clipped, the DIS heartbeat expires, when the entity Appearance is changed, or when the entity expires in the world.
  - Entity State Calculation Rate
    - The rate at which the Entity State parameters (angular velocity, linear velocity, linear acceleration) should be calculated. The more often, the more accurate sent Entity State PDUs will be.
  - Entity Appearance
    - Specifies the dynamic changes to the entities appearance attributes.
    - Refer to DIS Standard IEEE 1278.1 document for a breakdown.
  - Entity Capabilities
    - Represented as an int-32 field. A collection of fields which describe the capabilities of the Entity.
    - Refer to DIS Standard IEEE 1278.1 document for a breakdown.
  - Dead Reckoning Algorithm
    - The dead reckoning algorithm to use.
  - Dead Reckoning Position Threshold Meters
    - The position threshold in meters to use for dead reckoning. If the dead reckoning position deviates more than this value away from the actual position in any axis, a new Entity State PDU will be sent.
  - Dead Reckoning Orientation Threshold Degrees
    - The orientation threshold in degrees to use for dead reckoning. If the dead reckoning orientation deviates more than this value away from the actual orientation, a new Entity State PDU will be sent.

![DISSendComponentSettings](Resources/ReadMeImages/DIS/DISSendComponentSettings.png)

# HLA Send Actor Component

![HLASendComponent](Resources/ReadMeImages/HLA/HLASendComponent.png)

- The HLA Send Component handles basic sending HLA functionality for its associated HLA object.
- Contains various HLA related variables.
- Notable functions:
  - Get HLA Object Data

![HLASendComponentFunctions](Resources/ReadMeImages/HLA/HLASendComponentFunctions.png)

- Contains event bindings for:
  - Federation Joined

![HLASendComponentEvents](Resources/ReadMeImages/HLA/HLASendComponentEvents.png)

- Has variables for:
  - Attributes to publish
    - The list of attributes that can be published by this component.
  - Directed Interactions to Subscribe to
    - The list of interactions that can be directed toward this Unreal Engine actor that should be subscribed to.
  - Object Class
    - The HLA object class that will be represented by this Unreal Engine actor.

![HLASendComponentSettings](Resources/ReadMeImages/HLA/HLASendComponentSettings.png)

# DIS Interface

- The DIS Interface is required to implement for any actor that is desired to be a DIS entity.
- The DIS Interface allows for actors to appear in the Entity section of the DIS Enumeration Mappings UAsset described below.
- After adding the DIS Interface, make sure to implement the below functions as needed:
  - Its 'GetActorDISReceiveComponent' function and pass the DIS Receive Component of the actor as the return value.
  - Its 'GetActorDISSendComponent' function and pass the DIS Send Component of the actor as the return value

![DISInterface](Resources/ReadMeImages/DIS/DISInterface.png)

# HLA Interface

- The HLA Interface is required to implement for any actor that is desired to be an HLA object.
- The HLA Interface allows for actors to appear in the HLA Object section of the HLA Object Handle Mappings UAsset described below.
- After adding the HLA Interface, make sure to implement the below functions as needed:
  - Its 'GetActorHLAReceiveComponent' function and pass the HLA Receive Component of the actor as the return value.
  - Its 'GetActorHLASendComponent' function and pass the HLA Send Component of the actor as the return value

![HLAInterface](Resources/ReadMeImages/HLA/HLAInterface.png)

# DIS Enumeration Mappings

![DISEnumMappingsUAsset](Resources/ReadMeImages/DIS/DISEnumMappingsUAsset.png)

- The DIS Enumeration Mappings UAsset allows for mappings between DIS Enumerations and Unreal Engine actors to be made.
- To create a new DIS Enumeration Mapping UAsset:
  - Right click in the 'Content Browser' of Unreal Engine.
  - Hover over 'Blueprints' of the menu that appears.
  - Select the 'DIS Enumeration Mappings' option.
- Once created, mappings can be created by opening up the UAsset.
- The settings it contains are:
  - DIS Class Enumeration Mappings
    - Mapping of all available Actor to DIS Enumeration mappings.
  - Friendly Name
    - Friendly name of this mapping for easy user lookup
  - DIS Entity
    - The Unreal Engine actor that this mapping should point to.
      - _**NOTE**_: In order for actors to appear in this section, they need to implement the DIS Interface. See the [_**DIS Interface**_](#dis-interface) section above.
  - Associated DIS Enumerations
    - All desired DIS Enumerations that should point to this actor.
    - _**NOTE**_: The checkbox to the left of the Entity Type fields represents wildcards.
      - If the checkbox is enabled, the specific value given will be referenced.
      - If the checkbox is disabled, the value will be treated as a wildcard.
      - Ex: The below image would use wildcards for the Specific and Extra fields.
    - _**NOTE**_: If duplicate enumerations are found across multiple entities, an appropriate message is logged and the most recent encountered actor to enumeration mapping is used.
    - _**NOTE**_: If a DIS Enumeration is received on the network and no mapping exists for it, an appropriate message is logged and the packet is ignored.
    - For a breakdown of the individual elements of a DIS Enumeration, refer to the [Naval Postgraduate School's Documentation](http://faculty.nps.edu/brutzman/vrtp/mil/navy/nps/disenumerations/jdbehtmlfiles/pdu/28.htm#:~:text=Description%3A%20The%20type%20of%20entity,necessary%20for%20describing%20the%20entity.).

![DISEnumMappingsSettings](Resources/ReadMeImages/DIS/DISEnumMappingsSettings.png)

# HLA Handle Mappings

![HLAHandleMappingsUAsset](Resources/ReadMeImages/HLA/HLAHandleMappingsUAsset.png)

- The HLA Handle Mappings UAsset contains settings for HLA Objects and Interactions that will be handled by this Federate.
- To create a new HLA Subscription Mapping UAsset:
  - Right click in the 'Content Browser' of Unreal Engine.
  - Hover over 'Blueprints' of the menu that appears.
  - Select the 'HLA Handle Mappings' option.
- Once created, mappings can be created by opening up the UAsset.
- The settings it contains are:
  - HLA Object Handle Mappings
    - Friendly Name
      - Friendly name of this mapping for easy user lookup
    - HLA Object
      - The Unreal Engine actor that this handle should point to.
      - _**NOTE:**_ In order for actors to appear in this section, they need to implement the HLA Interface. See the [_**HLA Interface**_](#hla-interface) section above.
    - Object Class
      - The object class that represents this HLA object.
      - _**NOTE**_: These classes get generated from the objects listed in the FOM provided in the GRILL DIS Settings Project Settings.
    - Attributes to Subscribe to
      - The attributes of the given object that should be handled. The name of the attribute should be listed as it appears in the FOM (Ex: Health, Spatial, etc.)
    - Directed Interactions to Subscribe to
      - The interactions that can be directed toward the given object that should be subscribed to.
  - HLA Interaction Handle Mappings
    - Friendly Name
      - Friendly name of this mapping for easy user lookup
    - Interaction Class
      - The interaction class that represents this HLA interaction.
      - _**NOTE**_: These classes get generated from the interactions listed in the FOM provided in the GRILL DIS Settings Project Settings.

![HLAHandleMappingsSettings](Resources/ReadMeImages/HLA/HLAHandleMappingsSettings.png)

# Core Utilities Blueprint Function Library

- Stores general functions that can be used across the plugin such as data type conversions.
- Contains functions for converting between FStrings and byte arrays representations of the FStrings.

![CoreUtilitiesBPFLFunctions](Resources/ReadMeImages/CoreUtilitiesBPFLFunctions.png)

# Dead Reckoning Blueprint Function Library

- Contains functions for performing Dead Reckoning

![DeadReckoningBPFL](Resources/ReadMeImages/DeadReckoningBPFL.png)

# DIS Blueprint Function Library

- Contains functions for dead reckoning Entity State PDUs and for converting Entity State PDUs to Unreal Engine coordinates.

![DISBPFLFunctions](Resources/ReadMeImages/DIS/DISBPFLFunctions.png)

# Geospatial Blueprint Function Library

- Contains functions for converting between geospatial coordinates and Unreal Engine coordinates.
- Utilizes the GeoReferencing plugin made by Epic Games for conversions to and from Unreal Engine coordinates.

![GeospatialBPFLFunctions](Resources/ReadMeImages/GeospatialBPFLFunctions.png)

# HLA Blueprint Function Library

- Contains functions for converting between the generic HLAValue UObject and various Unreal Engine data types.
- Contains functions for converting between FStrings and byte arrays representations of the FStrings.

![HLABPFLFunctions](Resources/ReadMeImages/HLA/HLABPFLFunctions.png)

# PDU Conversion Blueprint Function Library

- Contains functions for converting PDU types to bytes.
  - This allows for sending of the PDUs for example.

![PDUConversions](Resources/ReadMeImages/DIS/PDUConversions.png)

# HLA Data Classes

- Received objects and interactions are represented by HLA data classes.
  - Objects are represented by HLA Object Data classes.
  - Interactions are represented by HLA Interaction Data classes.

> **HLA Object Data Class**

- A class is generated for each type of object detailed in the FOM given in the [**GRILL DIS for Unreal Project Settings**](#grill-dis-project-settings).

- The base class contains functions for:
  - Bind to Directed Interaction
  - Unbind from Directed Interaction
  - Update All Attributes Being Published
    - Sends new attribute values for all attributes declared to be published on the object to the connected RTI.
  - Update Attributes Values
    - Sends new attribute values for the specified attribute(s) to the connected RTI.

![HLAObjectDataFunctions](Resources/ReadMeImages/HLA/HLAObjectDataFunctions.png)

- Each generated class:
  - Contains its associated attributes.
  - Is given the approriate parent class as detailed in the FOM so attributes are inherited.
  - Contains dispatchers for each attribute to make handling attribute updates easier.

![HLAObjectDataEvents](Resources/ReadMeImages/HLA/HLAObjectDataEvents.png)

> **HLA Interaction Data Class**

- A class is generated for each type of interaction detailed in the FOM given in the [**GRILL DIS for Unreal Project Settings**](#grill-dis-project-settings).

- The base class contains functions for:
  - Send Directed Interaction
  - Send Interaction

![HLAInteractionDataFunctions](Resources/ReadMeImages/HLA/HLAInteractionDataFunctions.png)

- Each generated class:
  - Contains its associated parameters.
  - Is given the approriate parent class as detailed in the FOM so parameters are inherited.
