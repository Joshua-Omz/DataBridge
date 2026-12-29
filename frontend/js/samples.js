export const SAMPLES = {
  simple: `{
  "service": "DataBridge",
  "course": "IFT 403",
  "active": true,
  "version": 1,
  "author": {
    "name": "Joshua Omisanya",
    "track": "Integrative Programming"
  },
  "formats": [
    "json",
    "xml"
  ]
}`,
  nested: `<?xml version="1.0" encoding="UTF-8"?>
<shipment id="shp_403" status="in_transit">
  <origin>Lagos</origin>
  <destination>Abuja</destination>
  <note>Fragile <strong>electronics</strong> inside</note>
  <packages>
    <package sku="PKG-01" insured="true">
      <name>Router</name>
      <weightKg>1.25</weightKg>
      <tags>
        <tag>network</tag>
        <tag>hardware</tag>
      </tags>
    </package>
    <package sku="PKG-02" insured="false">
      <name>Ethernet Cable</name>
      <weightKg>0.4</weightKg>
      <tags>
        <tag>accessories</tag>
      </tags>
    </package>
  </packages>
</shipment>`,
  broken: `{
  "service": "DataBridge",
  "version": 1,
  "items": [
    "json",
    "xml"
  ,
  "missingCommaAfterObject": true
}`
};
