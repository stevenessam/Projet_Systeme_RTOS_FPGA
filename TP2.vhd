LIBRARY ieee;
USE ieee.std_logic_1164.ALL;
USE ieee.std_logic_unsigned.ALL;
ENTITY TP2 IS
PORT (
CLOCK_50 : IN STD_LOGIC;
KEY : IN STD_LOGIC_VECTOR (3 DOWNTO 0);
SW : IN STD_LOGIC_VECTOR (9 DOWNTO 0);
HEX0 : OUT STD_LOGIC_VECTOR(7 downto 0);
HEX1 : OUT STD_LOGIC_VECTOR(7 downto 0);
HEX2 : OUT STD_LOGIC_VECTOR(7 downto 0);
HEX3 : OUT STD_LOGIC_VECTOR(7 downto 0);
HEX4 : OUT STD_LOGIC_VECTOR(7 downto 0);
HEX5 : OUT STD_LOGIC_VECTOR(7 downto 0);
LEDR : OUT STD_LOGIC_VECTOR (9 DOWNTO 0);
DRAM_DQ : INOUT STD_LOGIC_VECTOR (15 DOWNTO 0);
DRAM_ADDR : OUT STD_LOGIC_VECTOR (12 DOWNTO 0);
DRAM_BA : OUT STD_LOGIC_VECTOR (1 DOWNTO 0);
DRAM_CAS_N, DRAM_RAS_N, DRAM_CLK : OUT STD_LOGIC;
DRAM_CKE, DRAM_CS_N, DRAM_WE_N : OUT STD_LOGIC;
DRAM_UDQM, DRAM_LDQM: OUT STD_LOGIC
);
END TP2;

ARCHITECTURE my_rtl OF TP2 IS

    COMPONENT unsavedtp3 IS
    PORT (
        hex0_external_connection_export     : OUT STD_LOGIC_VECTOR(7 DOWNTO 0); -- export
        hex1_external_connection_export     : OUT STD_LOGIC_VECTOR(7 DOWNTO 0); -- export
        hex2_external_connection_export     : OUT STD_LOGIC_VECTOR(7 DOWNTO 0); -- export
        hex3_external_connection_export     : OUT STD_LOGIC_VECTOR(7 DOWNTO 0); -- export
        hex4_external_connection_export     : OUT STD_LOGIC_VECTOR(7 DOWNTO 0); -- export
        hex5_external_connection_export     : OUT STD_LOGIC_VECTOR(7 DOWNTO 0); -- export
        key_external_connection_export      : IN  STD_LOGIC_VECTOR(3 DOWNTO 0) := (others => 'X'); -- export
        ledr_external_connection_export     : OUT STD_LOGIC_VECTOR(7 DOWNTO 0); -- export
        new_sdram_controller_0_wire_addr    : OUT STD_LOGIC_VECTOR(12 DOWNTO 0); -- addr
        new_sdram_controller_0_wire_ba      : OUT STD_LOGIC_VECTOR(1 DOWNTO 0);  -- ba
        new_sdram_controller_0_wire_cas_n   : OUT STD_LOGIC; -- cas_n
        new_sdram_controller_0_wire_cke     : OUT STD_LOGIC; -- cke
        new_sdram_controller_0_wire_cs_n    : OUT STD_LOGIC; -- cs_n
        new_sdram_controller_0_wire_dq      : INOUT STD_LOGIC_VECTOR(15 DOWNTO 0) := (others => 'X'); -- dq
        new_sdram_controller_0_wire_dqm     : OUT STD_LOGIC_VECTOR(1 DOWNTO 0); -- dqm
        new_sdram_controller_0_wire_ras_n   : OUT STD_LOGIC; -- ras_n
        new_sdram_controller_0_wire_we_n    : OUT STD_LOGIC; -- we_n
        switches_external_connection_export : IN  STD_LOGIC_VECTOR(7 DOWNTO 0) := (others => 'X'); -- export
        sys_sdram_pll_0_ref_clk_clk         : IN  STD_LOGIC := 'X'; -- clk
        sys_sdram_pll_0_sdram_clk_clk       : OUT STD_LOGIC -- clk
    );
    END COMPONENT;

BEGIN

    u0 : COMPONENT unsavedtp3
    PORT MAP (
        hex0_external_connection_export     => HEX0, -- hex0_external_connection.export
        hex1_external_connection_export     => HEX1, -- hex1_external_connection.export
        hex2_external_connection_export     => HEX2, -- hex2_external_connection.export
        hex3_external_connection_export     => HEX3, -- hex3_external_connection.export
        hex4_external_connection_export     => HEX4, -- hex4_external_connection.export
        hex5_external_connection_export     => HEX5, -- hex5_external_connection.export
        key_external_connection_export      => KEY, -- key_external_connection.export
        ledr_external_connection_export     => LEDR(7 DOWNTO 0), -- ledr_external_connection.export
        new_sdram_controller_0_wire_addr    => DRAM_ADDR, -- new_sdram_controller_0_wire.addr
        new_sdram_controller_0_wire_ba      => DRAM_BA, -- .ba
        new_sdram_controller_0_wire_cas_n   => DRAM_CAS_N, -- .cas_n
        new_sdram_controller_0_wire_cke     => DRAM_CKE, -- .cke
        new_sdram_controller_0_wire_cs_n    => DRAM_CS_N, -- .cs_n
        new_sdram_controller_0_wire_dq      => DRAM_DQ, -- .dq
        new_sdram_controller_0_wire_dqm(0)  => DRAM_LDQM, -- .dqm(0)
        new_sdram_controller_0_wire_dqm(1)  => DRAM_UDQM, -- .dqm(1)
        new_sdram_controller_0_wire_ras_n   => DRAM_RAS_N, -- .ras_n
        new_sdram_controller_0_wire_we_n    => DRAM_WE_N, -- .we_n
        switches_external_connection_export => SW(7 DOWNTO 0), -- switches_external_connection.export
        sys_sdram_pll_0_ref_clk_clk         => CLOCK_50, -- sys_sdram_pll_0_ref_clk.clk
        sys_sdram_pll_0_sdram_clk_clk       => DRAM_CLK -- sys_sdram_pll_0_sdram_clk.clk
    );
	 

END my_rtl;
